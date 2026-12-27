// captive_portal.cpp - the web server, and the trick that opens the drive page by itself.
//
// Two small helpers inside the ESP32:
//  1. A DNS server: when the phone asks "where is google.com?", it always answers "at the car" (192.168.4.1).
//  2. A web server: it gives out the drive page. Any page it does not know (like the "is there internet?" check a
//     phone does) is answered with a redirect to http://192.168.4.1/. That makes the phone open the drive page.
// Change this file when you want to: add a new phone "internet check" address to the list, or add a new web page.
//
// RULES: a web page request is NEVER a driver and NEVER counts as "still alive". Only a WebSocket does.
// Redirects use the car's number address, never a name. Set CAPTIVE_PORTAL_ENABLED to false to turn it all off.

#include <WebServer.h>
#include <DNSServer.h>
#include "car.h"
#include "web_page.h"

// The web server (port 80) and the DNS server (port 53).
WebServer webServer(WEB_SERVER_PORT);
DNSServer dnsServer;

// Starts the web server that gives out the drive page.
// The library needs to be handed the functions to call for each address. That is the second place in the program
// where a function is passed to a library (the first is the WebSocket event in network.cpp).
void startWebServer() {
  webServer.on("/", sendDrivePage);
  webServer.on("/favicon.ico", sendNoIcon);
  webServer.begin();
  Serial.println("Web server started");
}

// Makes every web address lead to the drive page, so the page pops up by itself when a phone joins the Wi-Fi.
void startCaptivePortal() {
  if (!CAPTIVE_PORTAL_ENABLED) {
    Serial.println("Captive portal is OFF: type http://" + CAR_IP_ADDRESS + " yourself");
    return;
  }

  // Answer every name lookup with the car's own address.
  IPAddress carAddress;
  carAddress.fromString(CAR_IP_ADDRESS.c_str());
  dnsServer.start(DNS_SERVER_PORT, "*", carAddress);

  // The "is there internet?" addresses that phones and computers ask for. Add new ones here.
  webServer.on("/generate_204", redirectToDrivePage);            // Android, Chrome
  webServer.on("/gen_204", redirectToDrivePage);                 // Android, Chrome
  webServer.on("/hotspot-detect.html", redirectToDrivePage);     // iPhone, iPad, Mac
  webServer.on("/library/test/success.html", redirectToDrivePage); // iPhone, iPad, Mac
  webServer.on("/connecttest.txt", redirectToDrivePage);         // Windows
  webServer.on("/ncsi.txt", redirectToDrivePage);                // Windows
  webServer.on("/redirect", redirectToDrivePage);                // Windows
  webServer.on("/canonical.html", redirectToDrivePage);          // Firefox
  webServer.on("/success.txt", redirectToDrivePage);             // Firefox

  // Any other address we do not know also goes to the drive page.
  webServer.onNotFound(redirectToDrivePage);
  Serial.println("Captive portal is ON");
}

// Answers waiting web page requests and DNS requests. Neither one waits: they only work if something is there.
void handleWebRequests() {
  if (CAPTIVE_PORTAL_ENABLED) {
    dnsServer.processNextRequest();
  }
  webServer.handleClient();
}

// Sends the drive page (the page itself is in web_page.h).
void sendDrivePage() {
  webServer.sendHeader("Cache-Control", "no-cache");
  webServer.send_P(200, "text/html", DRIVE_PAGE);
}

// Sends the phone to the drive page, by the car's number address (never by a name).
void redirectToDrivePage() {
  String drivePageAddress = "http://" + CAR_IP_ADDRESS + "/";
  webServer.sendHeader("Location", drivePageAddress, true);
  webServer.send(302, "text/plain", "");
}

// Browsers ask for a little tab icon. We do not have one, so we say "nothing here" (and do not redirect).
void sendNoIcon() {
  webServer.send(204, "text/plain", "");
}
