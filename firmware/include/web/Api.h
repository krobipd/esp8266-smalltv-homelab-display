// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * GeekMagic Open Firmware
 * Copyright (C) 2026 Times-Z
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef API_H
#define API_H

#include "web/Webserver.h"

/// Prueft den Bearer-Token. Liefert false und beantwortet die Anfrage bereits,
/// wenn der Zugang fehlt -- der Aufrufer kehrt dann sofort zurueck.
auto requireBearerToken(Webserver* webserver) -> bool;
/// Registriert eine Route, deren Handler nur bei gueltigem Passwort laeuft. Die
/// Pruefung haengt damit an der Routentabelle statt an einer wiederholten Zeile in
/// jedem Handler-Rumpf -- vergessen kann man sie so nicht mehr.
void geschuetzt(Webserver* webserver, const char* uri, HTTPMethod methode,
                void (*handler)(Webserver*));
void registerApiEndpoints(Webserver* webserver);
void handleOtaUpload(Webserver* webserver, int mode);
void handleOtaFinished(Webserver* webserver);
void handleReboot(Webserver* webserver);
void handleOtaStatus(Webserver* webserver);
void handleOtaCancel(Webserver* webserver);


void handleWifiScan(Webserver* webserver);
void handleWifiConnect(Webserver* webserver);
void handleWifiStatus(Webserver* webserver);

void handleNtpSync(Webserver* webserver);
void handleNtpStatus(Webserver* webserver);
void handleNtpConfigGet(Webserver* webserver);
void handleNtpConfigSet(Webserver* webserver);
void handleDisplayRotationGet(Webserver* webserver);
void handleDisplayRotationSet(Webserver* webserver);
void handleDisplayLanguageGet(Webserver* webserver);
void handleDisplayLanguageSet(Webserver* webserver);

void handleTokenCheck(Webserver* webserver);
void handleTokenSave(Webserver* webserver);

void handleLogsGet(Webserver* webserver);
void handleLogsDownload(Webserver* webserver);
void handleLogsClear(Webserver* webserver);

#endif  // API_H
