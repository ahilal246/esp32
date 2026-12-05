// ============================================================
//  The page you open on the phone  -  you do not need to edit
//  this file.
//
//    webServerBegin();   call once in setup(), after wifiBegin()
//
//    http://<camera address>/            full screen video page
//    http://<camera address>:81/stream   the bare video (VLC, OBS ...)
//
//  One phone at a time: a second one waits until the first closes
//  the page.
// ============================================================
#pragma once

void webServerBegin();
