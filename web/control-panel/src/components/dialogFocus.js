const cleanup = new WeakMap();

// Both confirmation dialogs contain only the Cancel and Confirm buttons.
export const vDialogFocus = {
  mounted(dialog) {
    const doc = dialog.ownerDocument;
    const previous = doc.activeElement;
    const choices = () => Array.from(dialog.querySelectorAll("button:not(:disabled)"));
    const trap = event => {
      if (event.key !== "Tab") return;
      const buttons = choices();
      const index = buttons.indexOf(doc.activeElement);
      const step = event.shiftKey ? -1 : 1;
      const next = index < 0 ? 0 : (index + step + buttons.length) % buttons.length;
      event.preventDefault();
      (buttons[next] || dialog).focus();
    };
    (choices()[0] || dialog).focus();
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
