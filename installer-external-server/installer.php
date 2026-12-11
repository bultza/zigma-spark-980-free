<?php
// Generated upload copies embed the explicitly authorized cloud response below.
// This endpoint deliberately serves those credentials. Base64 is not encryption.
header('Cache-Control: no-store');
header('X-Content-Type-Options: nosniff');
header('Content-Type: application/json');
$config = json_decode(base64_decode('__ZIGMA_RESPONSE_BASE64__', true) ?: '', true);
foreach (array('Certificate_Pem', 'Private_Key', 'End_Point', 'Region_Info') as $field) {
    if (!is_array($config) || !is_string($config[$field] ?? null) || $config[$field] === '') {
        http_response_code(503);
        echo json_encode(array('error' => 'Upload the prepared installer.php with its configured response'));
        exit;
    }
}
// health.php works without PATH_INFO, rewrites, query strings or environment variables.
// Retain the old /health route for already prepared experimental installers.
if (defined('ZIGMA_HEALTH') || ($_SERVER['PATH_INFO'] ?? '') === '/health') {
    echo json_encode(array('service' => 'zigma-external-register', 'protocol' => 1, 'experimental' => true));
    exit;
}
$response = array('Request_Result' => 'success', 'Cert_Changed' => 'true');
foreach (array('Certificate_Pem', 'Private_Key', 'End_Point', 'Region_Info') as $field) {
    $response[$field] = $config[$field];
}
// Any method/body gets the same response. No request parsing, storage or outbound calls.
echo json_encode($response, JSON_UNESCAPED_SLASHES);
