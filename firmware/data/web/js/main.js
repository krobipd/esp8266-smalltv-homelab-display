document.addEventListener("alpine:init", () => {
  // Vor dem Aufbau: Alpine kopiert die <template>-Inhalte, danach waere es zu spaet.
  document.documentElement.lang = SPRACHE;
  uebersetze(document.documentElement);
  Alpine.data("themeSwitcher", themeSwitcher);
  if (typeof otaUploadHandler !== "undefined")
    Alpine.data("otaUploadHandler", otaUploadHandler);
  if (typeof wifiHandler !== "undefined")
    Alpine.data("wifiHandler", wifiHandler);
  if (typeof ntpHandler !== "undefined") Alpine.data("ntpHandler", ntpHandler);
  if (typeof rotationHandler !== "undefined")
    Alpine.data("rotationHandler", rotationHandler);
  if (typeof rebootHandler !== "undefined")
    Alpine.data("rebootHandler", rebootHandler);
  if (typeof anmeldungHandler !== "undefined")
    Alpine.data("anmeldungHandler", anmeldungHandler);
  if (typeof slotsHandler !== "undefined")
    Alpine.data("slotsHandler", slotsHandler);
  if (typeof sicherungHandler !== "undefined")
    Alpine.data("sicherungHandler", sicherungHandler);
  if (typeof geraetHandler !== "undefined")
    Alpine.data("geraetHandler", geraetHandler);
});
