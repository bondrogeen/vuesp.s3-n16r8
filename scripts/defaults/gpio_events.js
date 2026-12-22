// GPIO examples on free pin GPIO4.
// Events come from ports with "isButton" enabled on the GPIO page.

// Click: toggle GPIO4.
on('btn_c', (gpio, value) => {
  $p4 = $p4 ? 0 : 255;
  log('btn_c', gpio, value, $p4);
});

// Long press: toggle GPIO4.
on('btn_l', (gpio, value) => {
  $p4 = $p4 ? 0 : 255;
  log('btn_l', gpio, value, $p4);
});

// Repeat while held: write the GPIO and value to the log.
on('btn_r', (gpio, value) => {
  log('btn_r', gpio, value);
});
