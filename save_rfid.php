<?php
date_default_timezone_set('Asia/Bangkok');
header('Content-Type: application/json');
error_reporting(E_ALL);
mysqli_report(MYSQLI_REPORT_ERROR | MYSQLI_REPORT_STRICT);

$conn = new mysqli("localhost","root","","test1");
if($conn->connect_error){
    http_response_code(500);
    echo json_encode(['status'=>'error','message'=>'Database connection failed']);
    exit();
}

// ------------------- รับค่า POST -------------------
$input = json_decode(file_get_contents('php://input'), true);

$uid    = $input['uid']    ?? $_POST['uid']    ?? '';
$name   = $input['name']   ?? $_POST['name']   ?? '';
$role   = $input['role']   ?? $_POST['role']   ?? 'student';
$action = $input['action'] ?? $_POST['action'] ?? 'entry';

if(empty($uid)){
    http_response_code(400);
    echo json_encode(['status'=>'error','message'=>'UID is required']);
    exit();
}

// ------------------- ดึงชื่อและ role จากฐานข้อมูลถ้ายังว่าง -------------------
if(empty($name) || empty($role)){
    $res = $conn->query("SELECT name, role FROM rfid_users WHERE uid='$uid' LIMIT 1");
    if($res && $res->num_rows>0){
        $row = $res->fetch_assoc();
        if(empty($name)) $name = $row['name'];
        if(empty($role)) $role = $row['role'];
    } else {
        if(empty($name)) $name='Unknown';
        if(empty($role)) $role='student';
    }
}

// ------------------- บันทึก log -------------------
$stmt = $conn->prepare("INSERT INTO access_logs (uid,name,role,action) VALUES (?,?,?,?)");
$stmt->bind_param("ssss",$uid,$name,$role,$action);

if($stmt->execute()){
    $response = [
        'status'=>'success',
        'message'=>'Access logged',
        'uid'=>$uid,
        'name'=>$name,
        'role'=>$role,
        'action'=>$action,
        'scan_time'=>date('Y-m-d H:i:s')
    ];

    echo json_encode($response, JSON_PRETTY_PRINT);

    // ------------------- ส่ง MQTT (ใช้ library MQTT ของ PHP ตัวอื่นหรือ PubSubClient) -------------------
    // ถ้าไม่ต้องการ MQTT ใน PHP ให้ comment ส่วนนี้ออก
    /*
    require_once __DIR__.'/phpMQTT.php';
    $mqtt = new phpMQTT('broker.hivemq.com', 1883, 'php_client_'.uniqid());
    if($mqtt->connect()){
        $mqtt->publish('test_rfid', json_encode($response), 0);
        $mqtt->close();
    }
    */
}else{
    http_response_code(500);
    echo json_encode(['status'=>'error','message'=>'Failed to insert log']);
}

$stmt->close();
$conn->close();
?>
