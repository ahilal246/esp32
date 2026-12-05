#include "web_server.h"

#include <Arduino.h>
#include <esp_camera.h>
#include <esp_http_server.h>
#include <esp_timer.h>
#include <lwip/sockets.h>
#include "config.h"

#if FILL_SCREEN
#define PICTURE_FIT "cover"     // fills the screen, cuts a little off the edges
#else
#define PICTURE_FIT "contain"   // whole picture, black bars where it does not fit
#endif

// ============================================================
//  The page: nothing but the video, full screen, landscape
// ============================================================
static const char PAGE[] = R"html(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="theme-color" content="#000000">
<link rel="icon" href="data:,">
<title>Camera</title>
<style>
html, body {
  margin: 0; height: 100%; overflow: hidden; background: #000;
  -webkit-tap-highlight-color: transparent;
}
#cam {
  position: fixed; left: 50%; top: 50%;
  width: 100vw; height: 100vh;
  width: 100dvw; height: 100dvh;
  transform: translate(-50%, -50%);
  object-fit: )html" PICTURE_FIT R"html(;
  pointer-events: none;
}
/* Phone held upright: turn the picture sideways, so it still fills the
   screen in landscape. Turn the phone to watch. */
@media (orientation: portrait) {
  #cam {
    width: 100vh; height: 100vw;
    width: 100dvh; height: 100dvw;
    transform: translate(-50%, -50%) rotate(90deg);
  }
}
</style>
</head>
<body>
<img id="cam" alt="">
<script>
var cam = document.getElementById('cam');
var streamUrl = 'http://' + location.hostname + ':81/stream';
var retryTimer = 0, idleCount = 0;

// (Not named start/stop: a function named stop would replace the browser's own window.stop)
function startVideo() {
  clearTimeout(retryTimer);
  if (cam.getAttribute('src')) window.stop();   // hang up the old video first
  cam.src = streamUrl + '?t=' + Date.now();
}

function stopVideo() {
  clearTimeout(retryTimer);
  window.stop();
  cam.removeAttribute('src');
}

// The video could not be opened: try again in a second
cam.onerror = function () {
  if (document.hidden) return;
  clearTimeout(retryTimer);
  retryTimer = setTimeout(startVideo, 1000);
};

// Screen off or another app in front: hang up. Back again: reconnect.
document.addEventListener('visibilitychange', function () {
  if (document.hidden) stopVideo(); else startVideo();
});

// Every 2 s ask the camera whether it is sending video. If it says no
// twice in a row (it restarted, the WiFi dropped ...) start it again.
setInterval(function () {
  if (document.hidden) return;
  var req = new XMLHttpRequest();
  req.open('GET', '/status?t=' + Date.now());
  req.timeout = 1500;
  req.onload = function () {
    if (req.responseText !== '0') { idleCount = 0; return; }
    if (++idleCount >= 2) { idleCount = 0; startVideo(); }
  };
  req.send();
}, 2000);

// Tap: real full screen, locked in landscape (where the phone allows it)
document.body.onclick = function () {
  var page = document.documentElement;
  var goFull = page.requestFullscreen || page.webkitRequestFullscreen;
  if (!goFull || document.fullscreenElement || document.webkitFullscreenElement) return;
  var done = goFull.call(page);
  if (done && done.then) done.then(function () {
    if (screen.orientation && screen.orientation.lock) {
      screen.orientation.lock('landscape').catch(function () {});
    }
  }).catch(function () {});
};

// Start the video once the page itself has loaded (no endless loading bar)
window.addEventListener('load', function () {
  if (!document.hidden) startVideo();
});
</script>
</body>
</html>
)html";

// ============================================================
//  The video: an endless row of JPEG pictures ("MJPEG")
// ============================================================
#define BOUNDARY "esp32cam-frame"   // marks where one picture ends and the next begins

static const char STREAM_TYPE[] = "multipart/x-mixed-replace;boundary=" BOUNDARY;
// Sent right after every picture: it ends that picture and starts the next one,
// so the browser shows each picture at once instead of waiting for the next.
static const char NEXT_PICTURE[] = "\r\n--" BOUNDARY "\r\nContent-Type: image/jpeg\r\n\r\n";

static volatile bool streaming = false;   // a phone is watching right now

static esp_err_t pageHandler(httpd_req_t* req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, PAGE, sizeof(PAGE) - 1);
}

// The page asks every 2 s whether the video is running: "1" yes, "0" no
static esp_err_t statusHandler(httpd_req_t* req) {
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  return httpd_resp_send(req, streaming ? "1" : "0", 1);
}

static esp_err_t streamHandler(httpd_req_t* req) {
  httpd_resp_set_type(req, STREAM_TYPE);
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");

  // Send every piece straight away instead of waiting to fill a packet (less delay)
  int noDelay = 1;
  setsockopt(httpd_req_to_sockfd(req), IPPROTO_TCP, TCP_NODELAY, &noDelay, sizeof(noDelay));

  if (httpd_resp_send_chunk(req, NEXT_PICTURE, sizeof(NEXT_PICTURE) - 1) != ESP_OK) return ESP_FAIL;
  streaming = true;
  Serial.println("Phone connected, sending video");

  const int64_t frameTime = 1000000 / CAMERA_FPS;   // microseconds between pictures
  int64_t nextFrame = esp_timer_get_time();
  int64_t reportStart = nextFrame;
  uint32_t frames = 0, bytes = 0, failures = 0;
  esp_err_t result = ESP_OK;

  while (result == ESP_OK) {
    // Not more than CAMERA_FPS pictures per second
    int64_t wait = nextFrame - esp_timer_get_time();
    if (wait > 0) delay(wait / 1000);
    nextFrame += frameTime;
    int64_t now = esp_timer_get_time();
    if (nextFrame < now) nextFrame = now;     // camera or WiFi slower: don't try to catch up

    camera_fb_t* picture = esp_camera_fb_get();   // newest picture (a JPEG)
    if (picture == nullptr) {
      Serial.println("Camera: no picture");
      if (++failures >= 10) ESP.restart();       // camera stuck: start over
      continue;
    }
    failures = 0;

    result = httpd_resp_send_chunk(req, (const char*)picture->buf, picture->len);
    if (result == ESP_OK) result = httpd_resp_send_chunk(req, NEXT_PICTURE, sizeof(NEXT_PICTURE) - 1);
    frames++;
    bytes += picture->len;
    esp_camera_fb_return(picture);                // give the memory back to the camera

    // Every 5 s show the real speed in the Serial Monitor
    int64_t elapsed = esp_timer_get_time() - reportStart;
    if (elapsed >= 5000000) {
      Serial.printf("Video: %.1f fps, %u KB per picture\n",
                    frames * 1000000.0f / elapsed, (unsigned)(bytes / frames / 1024));
      reportStart += elapsed;
      frames = 0;
      bytes = 0;
    }
  }

  streaming = false;
  Serial.println("Phone disconnected");
  return ESP_FAIL;   // closes the connection
}

void webServerBegin() {
  // Page server, port 80
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port      = 80;
  config.ctrl_port        = 32768;
  config.max_open_sockets = 5;
  config.lru_purge_enable = true;   // drop old idle connections when full

  httpd_handle_t pageServer = nullptr;
  if (httpd_start(&pageServer, &config) == ESP_OK) {
    httpd_uri_t page = {};
    page.uri     = "/";
    page.method  = HTTP_GET;
    page.handler = pageHandler;
    httpd_register_uri_handler(pageServer, &page);

    httpd_uri_t status = {};
    status.uri     = "/status";
    status.method  = HTTP_GET;
    status.handler = statusHandler;
    httpd_register_uri_handler(pageServer, &status);
  } else {
    Serial.println("Page server failed to start");
  }

  // Video server, port 81. A server of its own, so the never-ending
  // video does not block the page.
  config.server_port      = 81;
  config.ctrl_port        = 32769;
  config.max_open_sockets = 3;
  config.stack_size       = 8192;

  httpd_handle_t streamServer = nullptr;
  if (httpd_start(&streamServer, &config) == ESP_OK) {
    httpd_uri_t stream = {};
    stream.uri     = "/stream";
    stream.method  = HTTP_GET;
    stream.handler = streamHandler;
    httpd_register_uri_handler(streamServer, &stream);
  } else {
    Serial.println("Video server failed to start");
  }
}
