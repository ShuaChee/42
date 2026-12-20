// БП на LM317 — тестовая передняя панель (42 BioTech, 20.12.2026)
// Все размеры в мм. Значения с пометкой ИЗМЕРИТЬ — заглушки, снять штангенциркулем
// с ваших деталей или подобрать по тестовой полоске (coupon = true).

coupon = false;          // true — печатать полоску для подбора отверстий

panel_w = 160;  panel_h = 85;  panel_t = 2;   // KCD11 защёлкивается в панель ~1–2 мм (общие знания)
corner_hole_d = 3.2;  corner_in = 5;

deek_w = 71.6;  deek_h = 39.6; // корпус Deek-Robot за рамкой 71×39 (замер 20.12) + зазор 0,3 мм на сторону
deek_x = 50;  deek_y = 58;   // центр окна

pot_d = 7.5;  pot_x = 128; pot_y = 58;          // ИЗМЕРИТЬ: резьбовая втулка B10K150
kcd_w = 19.2; kcd_h = 13.2;                     // KCD11, типовой вырез 19×13 (общие знания)
kcd_y = 18;  kcd_xs = [22, 50, 78];             // клавиши: A (0,5 А), B (1 А), «Сеть»
ban_d = 6.5;  ban_y = 18; ban_xs = [118, 142];  // ИЗМЕРИТЬ: гнёзда «банан» № 106; «−» черный, «+» красный

module panel() {
  difference() {
    cube([panel_w, panel_h, panel_t]);
    translate([deek_x-deek_w/2, deek_y-deek_h/2, -1]) cube([deek_w, deek_h, panel_t+2]);
    translate([pot_x, pot_y, -1]) cylinder(d=pot_d, h=panel_t+2, $fn=64);
    for (x = kcd_xs) translate([x-kcd_w/2, kcd_y-kcd_h/2, -1]) cube([kcd_w, kcd_h, panel_t+2]);
    for (x = ban_xs) translate([x, ban_y, -1]) cylinder(d=ban_d, h=panel_t+2, $fn=64);
    for (x = [corner_in, panel_w-corner_in], y = [corner_in, panel_h-corner_in])
      translate([x, y, -1]) cylinder(d=corner_hole_d, h=panel_t+2, $fn=32);
  }
}

// Полоска для подбора: ряд 1 — «банан» 6,0/6,5/7,0/8,0; ряд 2 — потенциометр 7,0/7,5/9,5;
// ряд 3 — KCD11 18,8×12,8 и 19,2×13,2.
module coupon_strip() {
  difference() {
    cube([110, 62, panel_t]);
    for (i = [0:3]) translate([14+i*25, 50, -1]) cylinder(d=[6.0,6.5,7.0,8.0][i], h=panel_t+2, $fn=64);
    for (i = [0:2]) translate([14+i*25, 33, -1]) cylinder(d=[7.0,7.5,9.5][i], h=panel_t+2, $fn=64);
    for (i = [0:1]) translate([20+i*40-[18.8,19.2][i]/2, 13-[12.8,13.2][i]/2, -1])
      cube([[18.8,19.2][i], [12.8,13.2][i], panel_t+2]);
  }
}

if (coupon) coupon_strip(); else panel();
