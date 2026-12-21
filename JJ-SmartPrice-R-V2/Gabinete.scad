use <Base-Parede.scad>
// JJ SmartPrice R — dimensoes em mm. +Z aponta para o cliente, +Y para cima.
$fn=48;
part="assembly";
lcd_offset_x=-5;
lcd_offset_y=0;
lcd_width=60.5;
lcd_height=44.8;
lcd_support_depth=7.5;
scanner_diameter=21.3;
scanner_depth=14;
screen_angle=-9;
scanner_angle=13;
W=126; H=158;
module rounded(w,h,r) {offset(r=r) square([w-2*r,h-2*r],center=true);}
module slab(w,h,r,z,t){translate([0,0,z]) linear_extrude(t) rounded(w,h,r);}
module screen(){translate([0,39,45]) rotate([screen_angle,0,0]) children();}
module scan(){translate([0,-39,42]) rotate([scanner_angle,0,0]) children();}
module rear_points(){for(x=[-51,51],y=[-60,60]) translate([x,y,0]) children();}
module scan_points(){for(x=[-30,30],y=[-30,30]) translate([x,y,0]) children();}
module screen_points(){for(x=[-39,39],y=[-21,21]) translate([x,y,0]) children();}
module profile_cut(){
    // Dois planos encontram-se numa crista central; as curvas externas suavizam as quinas.
    screen() translate([-100,-100,0]) cube([200,200,100]);
    scan() translate([-100,-100,0]) cube([200,200,100]);
}
module shell(){
  difference(){
    hull(){slab(W-8,H-8,16,0,0.2);slab(W,H,18,7,0.2);slab(W,H,18,25,0.2);slab(W-8,H-6,15,56,0.2);}
    profile_cut();
    difference(){
      hull(){slab(W-14,H-14,13,-1,0.2);slab(W-6,H-6,15,8,0.2);slab(W-6,H-6,15,24,0.2);slab(W-14,H-12,12,55,0.2);}
      screen() translate([-100,-100,-3.2]) cube([200,200,100]);
      scan() translate([-100,-100,-3.2]) cube([200,200,100]);
    }
  }
}
module body(){
  difference(){
    union(){
      shell();
      for(x=[-51,51],y=[-60,60]) hull(){
        translate([x,y,0]) cylinder(d=10,h=12);
        translate([sign(x)*57,y,5]) cylinder(d=7,h=7);
      }
      screen() screen_points() translate([0,0,-lcd_support_depth]) cylinder(d=6.6,h=lcd_support_depth-.8);
      scan() scan_points() translate([0,0,-8]) cylinder(d=8,h=7);
    }
    rear_points() translate([0,0,-.2]) cylinder(d=2.65,h=10);
    screen() screen_points() translate([0,0,-lcd_support_depth-.15]) cylinder(d=1.75,h=4);
    screen() translate([lcd_offset_x,lcd_offset_y,0])
      hull(){slab(lcd_width,lcd_height,1,-5,.1);slab(lcd_width+4,lcd_height+4,2,.2,.1);}
    scan() slab(55,55,4,-9,12);
    scan() scan_points() translate([0,0,-7]) cylinder(d=2.65,h=8);
    // Saida inferior apenas para o fio; o plugue conecta pelo interior.
    translate([38,-80,-.2]) cube([11,14,8]);
  }
}
module reader(){
  difference(){
    union(){
      slab(68,68,5,0,3);
      hull(){slab(54.2,54.2,3.8,-.3,.4);slab(28,28,4,-scanner_depth-4,.3);}
    }
    hull(){slab(52,52,4,3.2,.2);slab(22,22,2,-scanner_depth+.6,.15);}
    translate([0,0,-scanner_depth-5]) cylinder(d=scanner_diameter-1.1,h=10);
    // Alojamento traseiro e passagem do conector/chicote.
    translate([0,0,-scanner_depth-5]) cylinder(d=scanner_diameter,h=5);
    translate([-5,-15,-scanner_depth-5]) cube([10,7,5]);
    scan_points() translate([0,0,-.2]) cylinder(d=3.35,h=3.5);
  }
}
module lid(){
  union(){
    lid_shell();
    translate([0,0,-22.4]) tongue();
  }
}
module lid_shell(){
  difference(){
    union(){
      slab(W-8,H-8,16,-3.4,3.4);
      difference(){
        slab(W-15,H-15,12,-.2,2.1);
        slab(W-19,H-19,10,-.3,2.4);
        rear_points() translate([0,0,-.4]) cylinder(d=18,h=3);
        translate([32,-77,-.4]) cube([24,10,3]);
      }
      // Dois olhais para abracadeira de nylon, do lado interno.
      for(y=[-49,-31]) translate([37,y,-.3]) cube([15,6,7]);
    }
    rear_points(){translate([0,0,-3.6]) cylinder(d=3.35,h=6);translate([0,0,-3.6]) cylinder(d=6.5,h=1.8);}
    for(y=[-49,-31]) translate([40,y-.4,2]) cube([8,7,3]);
    translate([38,-77,-3.6]) cube([11,8,5]);
  }
}
module badge(){
  difference(){
    slab(61,13,3,0,1.8);
    translate([0,0,1.05]) linear_extrude(1.1)
       text("JJ SMARTPRICE R",size=4.7,font="DejaVu Sans:style=Bold",halign="center",valign="center");
  }
}
if(part=="body") body();
if(part=="reader") translate([0,0,3]) rotate([180,0,0]) reader();
if(part=="lid") translate([0,0,15.6]) lid();
if(part=="badge") badge();
if(part=="assembly"){
 color("#20243B") body();
 color("#121426") lid();
 translate([0,0,-22.4]) color("#20243B") wall();
 scan() color("#24263A") reader();
 screen() color("#161724") translate([lcd_offset_x,lcd_offset_y,-3.0]) slab(63,46,1,0,1);
 scan() color("#101018") translate([0,0,-scanner_depth-.25]) cylinder(d=20.9,h=1);
 screen() translate([0,-32,.08]) color("#AA91FF") badge();
}
