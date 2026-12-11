<?php
declare(strict_types=1);
// Experimental vendor registration responder. Deploy with private configuration.
umask(0077);
header('Cache-Control: no-store');
header('X-Content-Type-Options: nosniff');
function reply(int $status, array $data): never {
    http_response_code($status);
    header('Content-Type: application/json');
    echo json_encode($data, JSON_UNESCAPED_SLASHES | JSON_THROW_ON_ERROR), "\n";
    exit;
}
$dir = realpath(getenv('ZIGMA_REGISTER_DIR') ?: '');
$doc = realpath($_SERVER['DOCUMENT_ROOT'] ?? __DIR__);
if (!$dir || !$doc || !is_writable($dir) || $dir === $doc ||
    str_starts_with($dir, $doc.DIRECTORY_SEPARATOR) || $dir === __DIR__ ||
    str_starts_with($dir, __DIR__.DIRECTORY_SEPARATOR)) {
    reply(503, ['error' => 'Configure private registration storage outside document root']);
}
$config = json_decode(@file_get_contents($dir.'/response.json') ?: '', true);
foreach (['Certificate_Pem', 'Private_Key', 'End_Point', 'Region_Info'] as $field) {
    if (!is_array($config) || !is_string($config[$field] ?? null) || $config[$field] === '') {
        reply(503, ['error' => 'Registration response is not configured']);
    }
}
// Do not forward arbitrary configuration keys or request data into the response.
$response = ['Request_Result' => 'success', 'Cert_Changed' => 'true'];
foreach (['Certificate_Pem', 'Private_Key', 'End_Point', 'Region_Info'] as $field) $response[$field] = $config[$field];
$path = $_SERVER['PATH_INFO'] ?? '';
if ($path === '/health') {
    if (!class_exists('SQLite3')) reply(503, ['error' => 'PHP SQLite3 extension required']);
    reply(200, ['service' => 'zigma-external-register', 'protocol' => 1, 'experimental' => true]);
}
if (!preg_match('~^/register(?:/([a-f0-9]{32}))?/?$~D', $path, $parts)) reply(404, ['error' => 'Not found']);
// Any method / empty, malformed or unexpected body gets the same response.
// Bound what we read; do not retain raw bodies, source IP, keys or account IDs.
$body = file_get_contents('php://input', false, null, 0, 16385);
$body = $body === false ? '' : $body;
$truncated = strlen($body) > 16384;
$data = $truncated ? null : json_decode($body, true);
$valid = is_array($data) && str_starts_with(ltrim($body), '{');
function field(array $data, string $key): ?string {
    $v = $data[$key] ?? null;
    return is_string($v) && preg_match('/^[a-zA-Z0-9_. -]{1,80}$/D', $v) ? $v : null;
}
try {
    $db = new SQLite3($dir.'/requests.sqlite');
    $db->enableExceptions(true);
    $db->busyTimeout(5000);
    $db->exec('CREATE TABLE IF NOT EXISTS requests (id INTEGER PRIMARY KEY, received_at TEXT NOT NULL, session_id TEXT, method TEXT, body_bytes INTEGER, truncated INTEGER, valid_json INTEGER, firmware_version TEXT, thing_type TEXT)');
    $stmt = $db->prepare('INSERT INTO requests(received_at, session_id, method, body_bytes, truncated, valid_json, firmware_version, thing_type) VALUES (:time,:session,:method,:bytes,:truncated,:valid,:version,:type)');
    $values = [':time' => gmdate('Y-m-d\TH:i:s\Z'), ':session' => $parts[1] ?? null,
        ':method' => substr($_SERVER['REQUEST_METHOD'] ?? '', 0, 16), ':bytes' => strlen($body),
        ':truncated' => (int)$truncated, ':valid' => (int)$valid,
        ':version' => $valid ? field($data, 'Firmware_Version') : null,
        ':type' => $valid ? field($data, 'Thing_Type') : null];
    foreach ($values as $key => $value) $stmt->bindValue($key, $value, $value === null ? SQLITE3_NULL : (is_int($value) ? SQLITE3_INTEGER : SQLITE3_TEXT));
    $stmt->execute();
    $db->close();
} catch (Throwable $e) {
    // Registration does not fail because statistics are unavailable. No request in log.
    error_log('Zigma registration: statistics unavailable');
}
reply(200, $response);
