// БП на LM317 — тестовая передняя панель (42 BioTech, 20.12.2026)
// Все размеры в мм. Версия 1 проверена сборкой 20.12.2026: все детали встали (Deek-Robot, B10K150 WH148, 3 × KCD11, 2 «банана»).

coupon = false;          // true — печатать полоску для подбора отверстий

panel_w = 160;  panel_h = 85;  panel_t = 2;
corner_hole_d = 3.2;  corner_in = 5;

deek_w = 71.6;  deek_h = 39.6; // корпус Deek-Robot 71×39 (замер 20.12) + зазор 0,3 мм на сторону
deek_x = 50;  deek_y = 58;

// Потенциометр B10K150 (WH148): втулка + выступ от проворота
pot_x = 128; pot_y = 58;
// по чертежу WH148: втулка M7×0,75; выступ 1,2 × 2,8 мм, внутренний край в 7,8 мм от оси
// (центр выступа ~8,4 мм), высота выступа ~0,8 мм; вид спереди: выводы вниз, выступ слева
pot_d   = 7.2;   // отверстие под втулку M7
tab_off = 8.4;   // проверено 20.12: от центра вала до центра выступа
tab_l   = 1.6;   // размер паза по радиусу (выступ 1,2 + зазор)
tab_w   = 3.2;   // размер паза поперёк (выступ 2,8 + зазор)
tab_ang = 180;   // 180 — выступ слева (вид спереди, выводы вниз)

// KCD11 по чертежу: рамка 15×10,5; корпус 13,2±0,2 × 8,4±0,1 (замер 20.12: ~14×8 с защёлками)
// вырез = корпус + ~0,1 мм на сторону; длинная сторона вертикально (клавиша качается вверх-вниз)
kcd_w = 8.6;  kcd_h = 13.4;   // проверено 20.12
kcd_y = 18;  kcd_xs = [22, 50, 78];             // клавиши: A (0,5 А), B (1 А), «Сеть»
ban_d = 6.5;  ban_y = 18; ban_xs = [118, 142];  // проверено 20.12: гнёзда «банан» № 106

module pot_hole(off) {
  translate([0,0,-1]) cylinder(d=pot_d, h=panel_t+2, $fn=64);
  rotate([0,0,tab_ang]) translate([off-tab_l/2, -tab_w/2, -1]) cube([tab_l, tab_w, panel_t+2]);
}

module panel() {
  difference() {
    cube([panel_w, panel_h, panel_t]);
    translate([deek_x-deek_w/2, deek_y-deek_h/2, -1]) cube([deek_w, deek_h, panel_t+2]);
    translate([pot_x, pot_y, 0]) pot_hole(tab_off);
    for (x = kcd_xs) translate([x-kcd_w/2, kcd_y-kcd_h/2, -1]) cube([kcd_w, kcd_h, panel_t+2]);
    for (x = ban_xs) translate([x, ban_y, -1]) cylinder(d=ban_d, h=panel_t+2, $fn=64);
    for (x = [corner_in, panel_w-corner_in], y = [corner_in, panel_h-corner_in])
      translate([x, y, -1]) cylinder(d=corner_hole_d, h=panel_t+2, $fn=32);
  }
}

// Полоска: ряд 1 — «банан» Ø6,0/6,5/7,0/8,0; ряд 2 — потенциометр Ø7,2 с пазом на 8,0/8,4/8,8 мм;
// ряд 3 — KCD11 8,4×13,2 / 8,6×13,4 / 8,8×13,6.
module coupon_strip() {
  difference() {
    cube([110, 62, panel_t]);
    for (i = [0:3]) translate([14+i*25, 52, -1]) cylinder(d=[6.0,6.5,7.0,8.0][i], h=panel_t+2, $fn=64);
    for (i = [0:2]) translate([22+i*33, 28, 0]) pot_hole([8.0,8.4,8.8][i]);
    for (i = [0:2]) translate([20+i*35-[8.4,8.6,8.8][i]/2, 10-[13.2,13.4,13.6][i]/2, -1])
      cube([[8.4,8.6,8.8][i], [13.2,13.4,13.6][i], panel_t+2]);
  }
}

if (coupon) coupon_strip(); else panel();
