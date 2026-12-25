const cleanup = new WeakMap();

// Restore adds category checkboxes and, after preview, expandable lists.
// Resolve the tab order on each press as controls appear or become disabled.
const focusable = "button:enabled, input:enabled:not([type=hidden]), summary";

export const vDialogFocus = {
  mounted(dialog) {
    const doc = dialog.ownerDocument;
    const previous = doc.activeElement;
    const choices = () => Array.from(dialog.querySelectorAll(focusable));
    const trap = event => {
      if (event.key !== "Tab") return;
      event.preventDefault();
      const controls = choices();
      if (!controls.length) return dialog.focus();
      const index = controls.indexOf(doc.activeElement);
      const step = event.shiftKey ? -1 : 1;
      const next = index < 0
        ? (event.shiftKey ? controls.length - 1 : 0)
        : (index + step + controls.length) % controls.length;
      controls[next].focus();
    };
    // Default to the non-destructive action, not the first category.
    const initial = choices();
    (initial.find(control => control.tagName === "BUTTON") || initial[0] || dialog).focus();
    doc.addEventListener("keydown", trap);
    cleanup.set(dialog, () => {
      doc.removeEventListener("keydown", trap);
      if (previous?.isConnected && !previous.disabled) previous.focus();
      else doc.querySelector(".active-window-slot .mac-window__bar h2")?.focus();
    });
  },
  beforeUnmount(dialog) {
    cleanup.get(dialog)?.();
    cleanup.delete(dialog);
  },
};
