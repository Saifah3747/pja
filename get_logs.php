<?php
header('Content-Type: application/json');

$conn = new mysqli("localhost","root","","test1");
if($conn->connect_error){
    http_response_code(500);
    echo json_encode(['status'=>'error','message'=>'DB connection failed']);
    exit();
}

$uid = $_GET['uid'] ?? '';
$limit = intval($_GET['limit'] ?? 50);

$sql = "SELECT * FROM access_logs ";
if(!empty($uid)) $sql .= "WHERE uid='$uid' ";
$sql .= "ORDER BY scan_time DESC LIMIT $limit";

$res = $conn->query($sql);

$logs = [];
while($row = $res->fetch_assoc()){
    $logs[] = $row;
}

echo json_encode($logs, JSON_PRETTY_PRINT);
$conn->close();
?>
