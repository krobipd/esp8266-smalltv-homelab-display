// Ein Abbild sagt selbst, was es ist -- niemand muss das in einem Auswahlfeld
// nachtragen. Nachgemessen an den ausgelieferten Abbildern (dist/):
//   firmware.bin  beginnt mit 0xE9 (Abbild-Kennung des Chips)
//   littlefs.bin  traegt ab Byte 8 die Zeichen "littlefs"
// Passt keins von beidem, wird NICHT geraten: eine falsch einsortierte Datei
// ueberschreibt den falschen Flash-Bereich, und dieses Geraet hat keinen
// Bootloader-Rueckfall.
const ART_FIRMWARE = "firmware";
const ART_DATEISYSTEM = "fs";

async function abbildArtErkennen(file) {
  const kopfBytes = new Uint8Array(await file.slice(0, 16).arrayBuffer());
  if (kopfBytes.length >= 1 && kopfBytes[0] === 0xe9) return ART_FIRMWARE;

  const kennung = "littlefs";
  let passt = kopfBytes.length >= 16;
  for (let i = 0; passt && i < kennung.length; i++) {
    if (kopfBytes[8 + i] !== kennung.charCodeAt(i)) passt = false;
  }
  return passt ? ART_DATEISYSTEM : null;
}

function artText(art) {
  if (art === ART_FIRMWARE) return "Firmware";
  if (art === ART_DATEISYSTEM) return T("Web interface (file system)");
  return "";
}

function otaUploadHandler() {
  return {
    uploading: false,
    uploadMessage: "",
    erkannteArt: null,
    erkanntText: "",
    progress: 0,
    etaText: "",
    xhr: null,

    async uploadFile() {
      const fileInput = this.$refs.fileInput;
      if (!fileInput.files.length) {
        this.uploadMessage = T("Please choose a file");
        return;
      }

      const file = fileInput.files[0];
      if (!file.name.toLowerCase().endsWith(".bin")) {
        this.uploadMessage = T("Only .bin files are allowed");
        return;
      }

      const art = await abbildArtErkennen(file);
      if (art === null) {
        this.uploadMessage =
          T("This file is neither a firmware nor a file system image. Nothing has been written.");
        return;
      }
      this.erkannteArt = art;
      this.erkanntText = artText(art);

      const endpoint =
        art === ART_FIRMWARE ? "/api/v1/ota/fw" : "/api/v1/ota/fs";

      // Pruefsumme des ganzen Abbilds: Das Geraet aktiviert nur, was unversehrt ankam --
      // der Updater selbst prueft sonst nur das erste Byte (kein Rollback auf diesem Chip).
      this.uploadMessage = T("Calculating the checksum …");
      const pruefsumme = md5Bytes(new Uint8Array(await file.arrayBuffer()));

      this.uploading = true;
      this.uploadMessage = "";
      this.progress = 0;
      this.etaText = "";

      const formData = new FormData();
      formData.append("file", file);

      this.xhr = new XMLHttpRequest();
      const startTime = Date.now();

      this.xhr.upload.onprogress = (e) => {
        if (e.lengthComputable) {
          const percent = Math.round((e.loaded / e.total) * 100);
          this.progress = percent;
          const elapsed = (Date.now() - startTime) / 1000;
          const rate = e.loaded / Math.max(elapsed, 0.001);
          const remaining = e.total - e.loaded;
          if (rate > 0) {
            const eta = Math.round(remaining / rate);
            this.etaText = T("about # s left", eta);
          } else {
            this.etaText = "";
          }
        } else {
          this.progress = Math.min(99, this.progress + 1);
        }
      };

      this.xhr.onload = async () => {
        this.uploading = false;
        try {
          if (this.xhr.status >= 200 && this.xhr.status < 300) {
            const data = JSON.parse(this.xhr.responseText || "{}");
            // Das Gerät antwortet auch bei einem abgelehnten Abbild mit HTTP 200 --
            // die Ablehnung steht in status ("error"), nicht im Statuscode. Ohne diese
            // Auswertung sah ein verworfenes Update wie ein gelungenes aus.
            const abgelehnt = data.status === "error";
            this.uploadMessage =
              (abgelehnt ? T("Rejected:") + " " : "") +
              T(data.message || (abgelehnt ? "Update rejected" : "Upload finished"));
            this.progress = abgelehnt ? 0 : 100;
            this.etaText = "";
          } else {
            this.uploadMessage =
              T("Error:") + " " + (this.xhr.responseText || this.xhr.status);
          }
        } catch (e) {
          this.uploadMessage = T("Upload finished");
        }
        this.xhr = null;
      };

      this.xhr.onerror = () => {
        this.uploading = false;
        this.uploadMessage = T("Upload failed");
        this.xhr = null;
      };

      this.xhr.onabort = () => {
        this.uploading = false;
        this.uploadMessage = T("Upload cancelled");
        this.xhr = null;
      };

      this.xhr.open("POST", endpoint);
      this.xhr.setRequestHeader("X-Abbild-MD5", pruefsumme);
      const token = localStorage.getItem("Authorization");
      if (token) {
        this.xhr.setRequestHeader("Authorization", `Bearer ${token}`);
      }
      this.xhr.send(formData);
    },

    /// Beim Auswaehlen der Datei sofort melden, was sie ist. So sieht man VOR dem
    /// Hochladen, welcher Bereich beschrieben wird -- eine Auswahl zum Vertippen
    /// gibt es nicht mehr, eine stille Entscheidung soll es aber auch nicht sein.
    async dateiGewaehlt() {
      this.uploadMessage = "";
      this.erkannteArt = null;
      this.erkanntText = "";
      const fileInput = this.$refs.fileInput;
      if (!fileInput || !fileInput.files.length) return;
      const art = await abbildArtErkennen(fileInput.files[0]);
      this.erkannteArt = art;
      this.erkanntText = artText(art);
      if (art === null) {
        this.uploadMessage =
          T("Unknown image, neither firmware nor file system.");
      }
    },

    async cancelUpload() {
      if (this.xhr) {
        try {
          this.xhr.abort();
        } catch (e) {
          // ignore
        }
      }

      try {
        await apiFetch("/api/v1/ota/cancel", { method: "POST" });
      } catch (e) {
        // ignore
      }
      this.uploading = false;
      this.progress = 0;
      this.etaText = "";
    },
  };
}
