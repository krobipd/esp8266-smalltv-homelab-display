function rotationHandler() {
  return {
    loading: false,
    rotation: 0,
    statusMsg: "",
    // Sprache der Meldungen auf dem Display -- eine Einstellung des Geräts, unabhängig
    // von der Sprache dieser Oberfläche.
    displaySprache: "en",
    spracheMsg: "",

    fetchRotation() {
      this.loading = true;
      apiFetch("/api/v1/display/rotation")
        .then((r) => r.json())
        .then((data) => {
          this.rotation = Number.isInteger(data.rotation) ? data.rotation : 0;
          this.statusMsg = "";
        })
        .catch((err) => {
          this.statusMsg = T("Rotation not available");
          console.error(err);
        })
        .finally(() => {
          this.loading = false;
        });
    },

    saveRotation() {
      this.loading = true;
      const payload = { rotation: Number(this.rotation) };

      apiFetch("/api/v1/display/rotation", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(payload),
      })
        .then((r) => r.json())
        .then((data) => {
          if (data.ok !== false && data.status !== "error") {
            this.rotation = Number.isInteger(data.rotation)
              ? data.rotation
              : payload.rotation;
            this.statusMsg = T("Rotation applied");
          } else {
            this.statusMsg = T(data.message || "Saving failed");
          }
        })
        .catch((err) => {
          this.statusMsg = T("Saving failed");
          console.error(err);
        })
        .finally(() => {
          this.loading = false;
        });
    },

    async spracheLaden() {
      try {
        const r = await apiFetch("/api/v1/display/language");
        const d = await r.json();
        if (d.language) this.displaySprache = d.language;
        else this.spracheMsg = T("Language not available");
      } catch (e) {
        this.spracheMsg = T("Language not available");
      }
    },

    async spracheSpeichern() {
      this.loading = true;
      try {
        const r = await apiFetch("/api/v1/display/language", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ language: this.displaySprache }),
        });
        const e = ergebnisVon(r, await r.json());
        this.spracheMsg = T(e.text || (e.ok ? "Language applied" : "Saving failed"));
      } catch (e) {
        this.spracheMsg = T("Saving failed");
      } finally {
        this.loading = false;
      }
    },

    init() {
      this.fetchRotation();
      this.spracheLaden();
    },
  };
}
