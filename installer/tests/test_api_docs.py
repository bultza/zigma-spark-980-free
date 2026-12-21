"""Keep the generated local API reference aligned with the C dispatcher."""

import json
import re
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/robot/src'
WEB = ROOT / 'src/web'
SPEC = json.loads((WEB / 'openapi.json').read_text())


def function(name, source):
    match = re.search(r'\b' + re.escape(name) + r'\s*\([^;{}]*\)\s*\{', source)
    if not match:
        raise AssertionError(f'Function {name} not found')
    start = match.end()
    depth = 1
    for offset in range(start, len(source)):
        if source[offset] == '{':
            depth += 1
        elif source[offset] == '}':
            depth -= 1
            if not depth:
                return source[start:offset]
    raise AssertionError(f'Function {name} not closed')


def literal_actions(body, variable='action'):
    return set(re.findall(r'!?strcmp\(\s*' + variable + r'\s*,\s*"([a-z_]+)"\s*\)', body))


def ref_schema(ref):
    prefix = '#/components/schemas/'
    assert ref.startswith(prefix)
    return SPEC['components']['schemas'][ref[len(prefix):]]


def action_schemas(path, method):
    variants = SPEC['paths'][path][method]['requestBody']['content']['application/json']['schema']['oneOf']
    return {ref_schema(item['$ref'])['properties']['action']['enum'][0]: ref_schema(item['$ref']) for item in variants}


def example_errors(value, schema, location='$'):
    """Check the JSON Schema subset used by this checked-in OpenAPI contract."""
    if '$ref' in schema:
        return example_errors(value, ref_schema(schema['$ref']), location)
    if 'allOf' in schema:
        return [error for part in schema['allOf'] for error in example_errors(value, part, location)]
    if 'oneOf' in schema:
        matches = sum(not example_errors(value, part, location) for part in schema['oneOf'])
        return [] if matches == 1 else [f'{location}: expected exactly one matching variant']
    kind = schema.get('type')
    correct = {'object': lambda x: isinstance(x, dict),
               'array': lambda x: isinstance(x, list),
               'string': lambda x: isinstance(x, str),
               'integer': lambda x: isinstance(x, int) and not isinstance(x, bool),
               'number': lambda x: isinstance(x, (int, float)) and not isinstance(x, bool),
               'boolean': lambda x: isinstance(x, bool)}
    if kind in correct and not correct[kind](value):
        return [f'{location}: expected {kind}']
    errors = []
    if 'enum' in schema and value not in schema['enum']:
        errors.append(f'{location}: outside enum')
    if isinstance(value, dict):
        for key in schema.get('required', []):
            if key not in value:
                errors.append(f'{location}.{key}: missing')
        for key, child in schema.get('properties', {}).items():
            if key in value:
                errors.extend(example_errors(value[key], child, location + '.' + key))
    elif isinstance(value, list):
        if len(value) < schema.get('minItems', 0) or len(value) > schema.get('maxItems', float('inf')):
            errors.append(f'{location}: invalid array length')
        for index, item in enumerate(value):
            errors.extend(example_errors(item, schema.get('items', {}), f'{location}[{index}]'))
    elif isinstance(value, str):
        if len(value) < schema.get('minLength', 0) or len(value) > schema.get('maxLength', float('inf')):
            errors.append(f'{location}: invalid string length')
        if 'pattern' in schema and not re.fullmatch(schema['pattern'], value):
            errors.append(f'{location}: invalid string pattern')
    elif isinstance(value, (int, float)) and not isinstance(value, bool):
        if value < schema.get('minimum', -float('inf')) or value > schema.get('maximum', float('inf')):
            errors.append(f'{location}: outside numeric range')
    return errors


class ApiDocumentation(unittest.TestCase):
    def test_generated_html_is_current(self):
        subprocess.run([sys.executable, str(WEB / 'generate-api-docs.py'), '--check'], check=True)

    def test_all_dispatcher_routes_are_documented(self):
        agent = (SRC / 'zigma_agent.c').read_text()
        api = function('api', agent)
        exact = re.findall(r'!strcmp\(method, "(GET|POST|PUT)"\)\s*&&\s*!strcmp\(url, "(/api[^\"]+)"\)', api)
        actual = {(path, method.lower()) for method, path in exact}
        prefixes = re.findall(r'!strcmp\(method, "(GET|POST|PUT)"\)\s*&&\s*!strncmp\(url, "(/api[^\"]+)"', api)
        mapping = {
            ('GET', '/api/map-library/'): [('/api/map-library/{uid}/preview', 'get')],
            ('GET', '/api/maps/'): [('/api/maps/{id}/preview', 'get')],
            ('GET', '/api/voices/'): [('/api/voices/{name}', 'get')],
            ('POST', '/api/schedules/'): [('/api/schedules/{id}/run', 'post')],
            ('POST', '/api/manual/'): [('/api/manual/' + name, 'post') for name in literal_actions(function('manual_web_api', (SRC / 'zigma_manual_web.h').read_text())) - {'status'}],
            ('POST', '/api/map-library/'): [('/api/map-library/' + name, 'post') for name in ('save','rename','trash','restore','purge')],
        }
        self.assertEqual(set(prefixes), set(mapping), 'A new dynamic route needs an inventory rule')
        for prefix in prefixes:
            actual.update(mapping[prefix])
        actual.update({('/api/manual/status','post'),('/api/sessions','get'),('/api/sessions/{id}','get'),('/api/sessions/{id}/map','get')})
        telegram = (SRC / 'zigma_telegram.h').read_text()
        actual.update((path, method.lower()) for method, path in re.findall(r'!strcmp\(method, "(GET|POST|PUT)"\)\s*&&\s*!strcmp\(url, "(/api[^\"]+)"\)', function('tg_api', telegram)))
        documented = {(path, method) for path, methods in SPEC['paths'].items() for method in ('get','post','put') if method in methods and path not in ('/api','/api/openapi.json')}
        self.assertEqual(actual, documented)

    def test_every_command_action_is_documented(self):
        agent = (SRC / 'zigma_agent.c').read_text()
        actual = literal_actions(function('issue', agent))
        self.assertEqual(actual, set(action_schemas('/api/commands', 'post')))
        self.assertEqual(actual, {'clean','pause','resume','dock','setfan','setwater','setoption','goto','area_clean','set_forbidden','room_clean','room_split','room_merge'})

    def test_every_setting_and_manual_action_is_documented(self):
        agent = (SRC / 'zigma_agent.c').read_text()
        actual_settings = literal_actions(function('settings_apply', agent))
        self.assertEqual(actual_settings, set(action_schemas('/api/settings', 'put')))
        manual = literal_actions(function('manual_web_api', (SRC / 'zigma_manual_web.h').read_text()))
        self.assertEqual(manual, {'wake','start','renew','status','stop'})
        self.assertEqual(manual, {path.rsplit('/',1)[1] for path in SPEC['paths'] if path.startswith('/api/manual/')})
        schedules = SPEC['components']['schemas']['Schedule']['properties']['action']['enum']
        source = function('validate_jobs', agent) + function('schedule_extra', (SRC / 'zigma_schedule_commands.h').read_text())
        actual_schedules = literal_actions(source) | literal_actions(source, 'a')
        self.assertEqual(set(schedules), actual_schedules)

    def test_documented_request_examples_match_schemas(self):
        checked = 0
        for path, methods in SPEC['paths'].items():
            for method, operation in methods.items():
                self.assertTrue(operation.get('summary') and operation.get('description'), (path, method))
                self.assertIn('200', operation.get('responses', {}), (path, method))
                if method not in ('post','put'):
                    continue
                request = operation['requestBody']['content']['application/json']
                schema = request['schema']
                examples = []
                if 'oneOf' in schema:
                    examples = [(ref_schema(ref['$ref'])['example'], ref_schema(ref['$ref'])) for ref in schema['oneOf']]
                else:
                    examples = [(request['example'], schema)]
                for example, variant in examples:
                    errors = example_errors(example, variant)
                    self.assertFalse(errors, (path, method, example, errors))
                    checked += 1
        self.assertGreaterEqual(checked, 50)


if __name__ == '__main__':
    unittest.main()
