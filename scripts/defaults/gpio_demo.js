// Demo sequence: blink free GPIO4 three times, then turn it off.
// Change 4 to another free GPIO from the GPIO page.

$p4 = 0;
$u0 = 0;
while ($u0 < 3) {
  $p4 = 255;
  wait(300ms);
  $p4 = 0;
  wait(300ms);
  $u0 = $u0 + 1;
}

$p4 = 0;
log('gpio_demo done');
