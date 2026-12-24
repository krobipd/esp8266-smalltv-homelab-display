function rebootHandler() {
  return {
    loading: false,
    message: "",
    async reboot() {
      this.loading = true;
      this.message = T("Restarting…");
      try {
        const res = await apiFetch("/api/v1/reboot", { method: "POST" });
        if (res.ok) {
          this.message = T("The device restarts…");
        } else {
          this.message = T("Restart failed");
        }
      } catch (e) {
        this.message = T("Error:") + " " + e;
      }
      setTimeout(() => {
        this.loading = false;
      }, 5000);
    },
  };
}
