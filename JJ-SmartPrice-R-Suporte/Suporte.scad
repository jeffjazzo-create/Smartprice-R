// JJ SmartPrice R V1. +Z: da parede ao gabinete. +Y: para cima.
$fn=40;
part="wall";
clearance=.45;
module rounded(w,h,r,z,t){
  translate([0,0,z]) linear_extrude(t)
    offset(r=r) square([w-2*r,h-2*r],center=true);
}
module along_y(profile, low, high){
  translate([0,high,0]) rotate([90,0,0])
    linear_extrude(high-low) polygon(profile);
}
module wall(){
  difference(){
    union(){
      rounded(94,114,8,0,6);
      for(side=[-1,1])
        scale([side,1,1]) along_y([
          [33.5+clearance,5.8],[45,5.8],[45,15],
          [28.9+clearance,15],[29+clearance,14]
        ],-47,46);
      // Batente inferior do encaixe.
      translate([-39,-51,5.8]) cube([78,5,8]);
    }
    for(y=[-35,0,35]){
      translate([0,y,-.2]) cylinder(d=5.5,h=6.5);
      translate([0,y,2.2]) cylinder(d=11,h=4);
    }
    // Parafuso de pressão opcional, acessível pela lateral direita.
    translate([28,-13,10.5]) rotate([0,90,0]) cylinder(d=2.6,h=18);
  }
}
module adapter(){
  difference(){
    union(){
      along_y([[-32.8,6.8],[32.8,6.8],[28.4,14.5],[-28.4,14.5]],-46,42);
      rounded(54,124,7,14,5);
      for(y=[-54,54])
        translate([0,y,0]) rounded(82,16,5,15.6,3.4);
    }
    for(x=[-32,32],y=[-54,54]){
      translate([x,y,15.4]) cylinder(d=4.5,h=5.5);
      translate([x,y,15.4]) cylinder(d=8.4,h=2.1);
    }
  }
}
if(part=="wall") wall();
if(part=="adapter") translate([0,0,19]) rotate([180,0,0]) adapter();
if(part=="assembly"){
  color("#20243B") wall();
  color("#AA91FF") adapter();
}
