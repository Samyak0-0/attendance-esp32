#include <WiFi.h>
#include <WebServer.h>

WebServer server(80);

const char* ssid = "ESP32_Attendance";
const char* password = "12345678";

#define MAX_STUDENTS 100

struct Attendance {
  String name;
  String roll;
  String group;
};

Attendance records[MAX_STUDENTS];
int studentCount = 0;

bool attendanceOpen = false;

String attendanceDate = "";
String courseCode = "";
String allowedGroup = "";

const char teacherPage[] PROGMEM = R"rawliteral(

<!DOCTYPE html>
<html>
<head>
<title>ESP32 Attendance</title>

<style>
body{
    font-family:Arial;
    margin:40px;
}

input,button{
    padding:10px;
    margin:5px;
    font-size:16px;
}

button{
    cursor:pointer;
}

#qr{
    margin-top:20px;
    font-size:18px;
}

</style>

</head>

<body>

<h2>ESP32 Attendance System</h2>

<label>Date:</label>
<input id="date" type="date">
<br>

<label>Course Code:</label>
<input id="course">
<br>

<label>Group:</label>
<input id="group">

<br>

<button onclick="startAttendance()">
Start Attendance
</button>

<button onclick="stopAttendance()">
Stop Attendance
</button>

<br><br>

<h3>
Students Present:
<span id="count">0</span>
</h3>


// <div id="qr">
// Attendance QR URL:
// <br>
// <b>
// http://192.168.4.1/attendance
// </b>
// </div>

<div id="qr" style="display:none">

<h3>Scan QR</h3>

// <img 
// id="qrImage"
// width="250"
// >

</div>

<br>

<button onclick="downloadCSV()">
Download CSV
</button>


<script>

function startAttendance(){

let d=document.getElementById("date").value;
let c=document.getElementById("course").value;
let g=document.getElementById("group").value;


fetch(
"/start",
{
method:"POST",
headers:{
"Content-Type":
"application/x-www-form-urlencoded"
},
body:
"date="+encodeURIComponent(d)+
"&course="+encodeURIComponent(c)+
"&group="+encodeURIComponent(g)
}
)
.then(r=>r.text())
.then(alert);

}



function stopAttendance(){

fetch("/stop")
.then(r=>r.text())
.then(alert);

}



function updateCount(){

fetch("/count")
.then(r=>r.text())
.then(
c=>{
document.getElementById("count").innerHTML=c;
}
);

}


setInterval(updateCount,1000);


function downloadCSV(){

window.location="/download";

}


</script>


</body>
</html>

)rawliteral";





void setup(){

Serial.begin(115200);


WiFi.softAP(
    ssid,
    password
);


Serial.println();
Serial.println("WiFi AP Started");

Serial.print("IP: ");
Serial.println(
    WiFi.softAPIP()
);



server.on("/", HTTP_GET, [](){

server.send(
200,
"text/html",
teacherPage
);

});





server.on("/start", HTTP_POST, [](){

attendanceDate =
server.arg("date");

courseCode =
server.arg("course");

allowedGroup =
server.arg("group");


studentCount=0;

attendanceOpen=true;


server.send(
200,
"text/plain",
"Attendance Started"
);


});






server.on("/stop", HTTP_GET, [](){

attendanceOpen=false;


server.send(
200,
"text/plain",
"Attendance Stopped"
);


});








server.on("/attendance", HTTP_POST, [](){


if(!attendanceOpen){

server.send(
200,
"text/plain",
"CLOSED"
);

return;

}



String name =
server.arg("name");


String roll =
server.arg("roll");


String group =
server.arg("group");



if(group != allowedGroup){

server.send(
200,
"text/plain",
"WRONG_GROUP"
);

return;

}




for(int i=0;i<studentCount;i++){

if(records[i].roll == roll){

server.send(
200,
"text/plain",
"DUPLICATE"
);

return;

}

}






if(studentCount >= MAX_STUDENTS){

server.send(
200,
"text/plain",
"FULL"
);

return;

}




records[studentCount].name=name;
records[studentCount].roll=roll;
records[studentCount].group=group;


studentCount++;


server.send(
200,
"text/plain",
"MARKED"
);


});







server.on("/count", HTTP_GET, [](){

server.send(
200,
"text/plain",
String(studentCount)
);


});








server.on("/download", HTTP_GET, [](){


String csv;


csv += "Date,Course,Group,Name,Roll\n";


for(int i=0;i<studentCount;i++){


csv += attendanceDate;
csv += ",";

csv += courseCode;
csv += ",";

csv += records[i].group;
csv += ",";

csv += records[i].name;
csv += ",";

csv += records[i].roll;

csv += "\n";


}




server.sendHeader(
"Content-Disposition",
"attachment; filename=attendance.csv"
);


server.send(
200,
"text/csv",
csv
);



});






server.on("/attendance", HTTP_GET, [](){

server.send(
200,
"text/plain",
"Send POST request"
);

});






server.begin();


Serial.println("HTTP Server Started");

}



void loop(){

server.handleClient();

}