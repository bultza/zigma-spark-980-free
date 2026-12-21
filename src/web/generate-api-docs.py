#!/usr/bin/env python3
"""Render the local API reference from the checked-in OpenAPI description."""

import argparse
import html
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
METHODS = ('get', 'post', 'put', 'patch', 'delete')


def esc(value):
    return html.escape(str(value), quote=True)


def ref_name(ref):
    prefix = '#/components/schemas/'
    if not ref.startswith(prefix):
        raise ValueError(f'Unsupported schema reference: {ref}')
    return ref[len(prefix):]


def resolved(spec, schema):
    if '$ref' in schema:
        return spec['components']['schemas'][ref_name(schema['$ref'])]
    return schema


def schema_type(spec, schema):
    if '$ref' in schema:
        return ref_name(schema['$ref'])
    kind = schema.get('type', 'object')
    if kind == 'array':
        return f"array of {schema_type(spec, schema.get('items', {}))}"
    if 'enum' in schema:
        return ' / '.join(map(str, schema['enum']))
    return kind


def properties(spec, schema, prefix='', depth=0):
    schema = resolved(spec, schema)
    if 'allOf' in schema:
        rows = []
        for item in schema['allOf']:
            rows.extend(properties(spec, item, prefix, depth))
        return rows
    required = set(schema.get('required', []))
    rows = []
    for name, value in schema.get('properties', {}).items():
        path = f'{prefix}.{name}' if prefix else name
        rows.append((path, schema_type(spec, value), name in required,
                     value.get('description', resolved(spec, value).get('description', ''))))
        child = resolved(spec, value)
        if depth < 2 and child.get('type') == 'object' and child.get('properties'):
            rows.extend(properties(spec, child, path, depth + 1))
        if depth < 2 and child.get('type') == 'array':
            item = resolved(spec, child.get('items', {}))
            if item.get('type') == 'object' and item.get('properties'):
                rows.extend(properties(spec, item, path + '[]', depth + 1))
    return rows


def field_table(spec, schema):
    rows = properties(spec, schema)
    if not rows:
        return '<p>No JSON fields.</p>'
    body = ''.join(
        f'<tr><td><code>{esc(path)}</code></td><td>{esc(kind)}</td>'
        f'<td>{"Yes" if required else "No"}</td><td>{esc(description)}</td></tr>'
        for path, kind, required, description in rows
    )
    return ('<div class="table-wrap"><table><thead><tr><th>Field</th><th>Type / values</th>'
            '<th>Required</th><th>Meaning</th></tr></thead><tbody>' + body + '</tbody></table></div>')


def schema_variants(spec, schema):
    if 'oneOf' in schema:
        return [resolved(spec, item) for item in schema['oneOf']]
    return [resolved(spec, schema)]


def action_name(schema):
    action = schema.get('properties', {}).get('action', {})
    return action.get('enum', [schema.get('title', 'Request')])[0]


def operation_id(method, path):
    return method + '-' + ''.join(c if c.isalnum() else '-' for c in path).strip('-')


def render(spec):
    tags = [tag['name'] for tag in spec.get('tags', [])]
    groups = {tag: [] for tag in tags}
    for path, methods in spec['paths'].items():
        for method in METHODS:
            if method in methods:
                operation = methods[method]
                tag = operation['tags'][0]
                groups.setdefault(tag, []).append((path, method, operation))
    blocks = []
    navigation = []
    for tag, items in groups.items():
        if not items:
            continue
        tag_id = 'tag-' + ''.join(c if c.isalnum() else '-' for c in tag.lower())
        navigation.append(f'<a href="#{tag_id}">{esc(tag)}</a>')
        blocks.append(f'<h2 id="{tag_id}">{esc(tag)}</h2>')
        for path, method, operation in items:
            oid = operation_id(method, path)
            blocks.append(f'<section class="operation" id="{oid}"><h3><span class="method {method}">{method.upper()}</span> <code>{esc(path)}</code></h3>')
            blocks.append(f'<p class="summary">{esc(operation["summary"])}</p>')
            if operation.get('description'):
                blocks.append(f'<p>{esc(operation["description"])}</p>')
            if operation.get('parameters'):
                blocks.append('<h4>Parameters</h4>')
                for param in operation['parameters']:
                    blocks.append(f'<p><code>{esc(param["name"])}</code> ({esc(param["in"])}): {esc(param.get("description", ""))}</p>')
            content = operation.get('requestBody', {}).get('content', {})
            request = content.get('application/json', {})
            if request:
                blocks.append('<h4>JSON request</h4>')
                for variant in schema_variants(spec, request['schema']):
                    if 'oneOf' in request['schema']:
                        blocks.append(f'<h5><code>{esc(action_name(variant))}</code></h5>')
                    if variant.get('description'):
                        blocks.append(f'<p>{esc(variant["description"])}</p>')
                    blocks.append(field_table(spec, variant))
                    if 'example' in variant:
                        blocks.append('<pre><code>' + esc(json.dumps(variant['example'], indent=2, ensure_ascii=False)) + '</code></pre>')
                if 'example' in request:
                    blocks.append('<pre><code>' + esc(json.dumps(request['example'], indent=2, ensure_ascii=False)) + '</code></pre>')
            if operation.get('responses'):
                blocks.append('<h4>Responses</h4><ul>')
                for status, response in operation['responses'].items():
                    blocks.append(f'<li><code>{esc(status)}</code> {esc(response.get("description", ""))}</li>')
                blocks.append('</ul>')
                success = operation['responses'].get('200', {})
                schema = success.get('content', {}).get('application/json', {}).get('schema')
                if schema:
                    blocks.append('<h4>200 response fields</h4>')
                    blocks.append(field_table(spec, schema))
            blocks.append('</section>')
    title = esc(spec['info']['title'])
    intro = esc(spec['info']['description'])
    return ('<!doctype html>\n<html lang="en">\n<head>\n<meta charset="utf-8">\n'
            '<meta name="viewport" content="width=device-width, initial-scale=1">\n'
            f'<title>{title}</title>\n<link rel="stylesheet" href="/api.css">\n</head>\n<body>\n'
            '<main><header><nav><a href="/">← Robot web interface</a> <a href="/api/openapi.json">OpenAPI JSON</a></nav>'
            f'<h1>{title}</h1><p>{intro}</p>'
            '<p>All robot data and commands require <code>Authorization: Bearer &lt;robot access password&gt;</code>. '
            'Write requests also require <code>Content-Type: application/json</code> and '
            '<code>X-Zigma-Request: 1</code>. Browser navigation does not attach the web interface password. '
            'The documentation itself is public.</p>'
            '<p>An accepted command means dispatched, not physically completed. Check <code>GET /api/status</code> '
            'and robot feedback. Available operations depend on the exact firmware and reported capabilities.</p>'
            '<p>Named persistent rectangular areas are not implemented. Room IDs belong to the current native map layout '
            'and may change after editing.</p></header>'
            '<nav class="index" aria-label="API sections">' + ''.join(navigation) + '</nav>\n'
            + '\n'.join(blocks) + '\n</main>\n</body>\n</html>\n')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true', help='fail if api.html differs from OpenAPI')
    args = parser.parse_args()
    spec = json.loads((HERE / 'openapi.json').read_text())
    result = render(spec)
    target = HERE / 'api.html'
    if args.check:
        if not target.is_file() or target.read_text() != result:
            raise SystemExit('api.html is stale; run generate-api-docs.py')
    else:
        target.write_text(result)


if __name__ == '__main__':
    main()
