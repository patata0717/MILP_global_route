\ Global routing ILP for gr1_4_4
\ GridMap 4x4, routing_capacity = 1, nets = 3

Minimize
  obj: 5 z_n1_p1 + 5 z_n1_p2 + 5 z_n1_p3 + 5 z_n1_p4 + 5 z_n1_p5 + 5 z_n1_p6 + 5 z_n1_p7 + 5 z_n1_p8 + 5 z_n1_p9 + 5 z_n1_p10 + 7 z_n1_p11 + 7 z_n1_p12 + 7 z_n1_p13 + 7 z_n1_p14 + 7 z_n1_p15 + 7 z_n1_p16 + 7 z_n1_p17 + 7 z_n1_p18 + 7 z_n1_p19 + 7 z_n1_p20 + 7 z_n1_p21 + 7 z_n1_p22 + 7 z_n1_p23 + 7 z_n1_p24 + 7 z_n1_p25 + 7 z_n1_p26 + 7 z_n1_p27 + 7 z_n1_p28 + 7 z_n1_p29 + 7 z_n1_p30 + 5 z_n2_p1 + 5 z_n2_p2 + 5 z_n2_p3 + 5 z_n2_p4 + 5 z_n2_p5 + 5 z_n2_p6 + 5 z_n2_p7 + 5 z_n2_p8 + 5 z_n2_p9 + 5 z_n2_p10 + 7 z_n2_p11 + 7 z_n2_p12 + 7 z_n2_p13 + 7 z_n2_p14 + 7 z_n2_p15 + 7 z_n2_p16 + 7 z_n2_p17 + 7 z_n2_p18 + 7 z_n2_p19 + 7 z_n2_p20 + 7 z_n2_p21 + 7 z_n2_p22 + 7 z_n2_p23 + 7 z_n2_p24 + 7 z_n2_p25 + 7 z_n2_p26 + 7 z_n2_p27 + 7 z_n2_p28 + 7 z_n2_p29 + 7 z_n2_p30 + 3 z_n3_p1 + 5 z_n3_p2 + 5 z_n3_p3 + 5 z_n3_p4 + 5 z_n3_p5 + 5 z_n3_p6 + 5 z_n3_p7 + 5 z_n3_p8 + 5 z_n3_p9 + 5 z_n3_p10 + 5 z_n3_p11 + 5 z_n3_p12 + 5 z_n3_p13 + 7 z_n3_p14 + 7 z_n3_p15 + 7 z_n3_p16 + 7 z_n3_p17 + 7 z_n3_p18 + 7 z_n3_p19 + 7 z_n3_p20 + 7 z_n3_p21 + 7 z_n3_p22 + 7 z_n3_p23 + 7 z_n3_p24 + 7 z_n3_p25 + 7 z_n3_p26 + 7 z_n3_p27 + 7 z_n3_p28 + 7 z_n3_p29 + 7 z_n3_p30

Subject To
  net1_choose_one: z_n1_p1 + z_n1_p2 + z_n1_p3 + z_n1_p4 + z_n1_p5 + z_n1_p6 + z_n1_p7 + z_n1_p8 + z_n1_p9 + z_n1_p10 + z_n1_p11 + z_n1_p12 + z_n1_p13 + z_n1_p14 + z_n1_p15 + z_n1_p16 + z_n1_p17 + z_n1_p18 + z_n1_p19 + z_n1_p20 + z_n1_p21 + z_n1_p22 + z_n1_p23 + z_n1_p24 + z_n1_p25 + z_n1_p26 + z_n1_p27 + z_n1_p28 + z_n1_p29 + z_n1_p30 = 1
  net2_choose_one: z_n2_p1 + z_n2_p2 + z_n2_p3 + z_n2_p4 + z_n2_p5 + z_n2_p6 + z_n2_p7 + z_n2_p8 + z_n2_p9 + z_n2_p10 + z_n2_p11 + z_n2_p12 + z_n2_p13 + z_n2_p14 + z_n2_p15 + z_n2_p16 + z_n2_p17 + z_n2_p18 + z_n2_p19 + z_n2_p20 + z_n2_p21 + z_n2_p22 + z_n2_p23 + z_n2_p24 + z_n2_p25 + z_n2_p26 + z_n2_p27 + z_n2_p28 + z_n2_p29 + z_n2_p30 = 1
  net3_choose_one: z_n3_p1 + z_n3_p2 + z_n3_p3 + z_n3_p4 + z_n3_p5 + z_n3_p6 + z_n3_p7 + z_n3_p8 + z_n3_p9 + z_n3_p10 + z_n3_p11 + z_n3_p12 + z_n3_p13 + z_n3_p14 + z_n3_p15 + z_n3_p16 + z_n3_p17 + z_n3_p18 + z_n3_p19 + z_n3_p20 + z_n3_p21 + z_n3_p22 + z_n3_p23 + z_n3_p24 + z_n3_p25 + z_n3_p26 + z_n3_p27 + z_n3_p28 + z_n3_p29 + z_n3_p30 = 1

  cap_00_10: z_n1_p2 + z_n1_p3 + z_n1_p4 + z_n1_p6 + z_n1_p12 + z_n1_p13 + z_n1_p14 + z_n1_p15 + z_n1_p17 + z_n1_p18 + z_n1_p19 + z_n1_p20 + z_n1_p22 + z_n1_p24 + z_n1_p26 + z_n1_p27 + z_n2_p3 + z_n2_p12 + z_n2_p13 + z_n2_p21 + z_n3_p2 + z_n3_p8 + z_n3_p10 + z_n3_p17 <= 1
  cap_10_20: z_n1_p4 + z_n1_p15 + z_n1_p17 + z_n1_p19 + z_n1_p20 + z_n1_p22 + z_n1_p27 + z_n2_p3 + z_n2_p6 + z_n2_p9 + z_n2_p13 + z_n2_p16 + z_n2_p24 + z_n2_p28 + z_n3_p4 + z_n3_p6 + z_n3_p13 + z_n3_p14 + z_n3_p18 + z_n3_p19 + z_n3_p20 + z_n3_p21 + z_n3_p22 + z_n3_p24 + z_n3_p28 + z_n3_p29 <= 1
  cap_20_30: z_n1_p15 + z_n1_p22 + z_n1_p27 + z_n2_p2 + z_n2_p3 + z_n2_p5 + z_n2_p6 + z_n2_p7 + z_n2_p9 + z_n2_p12 + z_n2_p13 + z_n2_p15 + z_n2_p17 + z_n2_p18 + z_n2_p22 + z_n2_p24 + z_n2_p26 + z_n3_p18 + z_n3_p24 + z_n3_p25 + z_n3_p29 <= 1
  cap_01_11: z_n1_p5 + z_n1_p7 + z_n1_p8 + z_n1_p11 + z_n1_p12 + z_n1_p23 + z_n1_p25 + z_n1_p26 + z_n1_p28 + z_n1_p29 + z_n1_p30 + z_n2_p1 + z_n2_p6 + z_n2_p7 + z_n2_p13 + z_n2_p14 + z_n2_p15 + z_n2_p16 + z_n2_p20 + z_n2_p27 + z_n3_p3 + z_n3_p9 + z_n3_p10 + z_n3_p17 + z_n3_p19 + z_n3_p30 <= 1
  cap_11_21: z_n1_p6 + z_n1_p7 + z_n1_p18 + z_n1_p19 + z_n1_p24 + z_n1_p25 + z_n1_p28 + z_n1_p29 + z_n1_p30 + z_n2_p1 + z_n2_p2 + z_n2_p7 + z_n2_p8 + z_n2_p12 + z_n2_p14 + z_n2_p18 + z_n2_p21 + z_n2_p23 + z_n2_p24 + z_n2_p29 + z_n3_p5 + z_n3_p11 + z_n3_p13 + z_n3_p15 + z_n3_p16 + z_n3_p17 + z_n3_p19 + z_n3_p20 + z_n3_p23 + z_n3_p27 + z_n3_p28 <= 1
  cap_21_31: z_n1_p15 + z_n1_p20 + z_n1_p24 + z_n1_p28 + z_n1_p30 + z_n2_p1 + z_n2_p8 + z_n2_p10 + z_n2_p16 + z_n2_p20 + z_n2_p21 + z_n2_p23 + z_n2_p26 + z_n2_p28 + z_n3_p14 + z_n3_p15 + z_n3_p16 + z_n3_p18 + z_n3_p21 + z_n3_p25 + z_n3_p26 + z_n3_p29 <= 1
  cap_02_12: z_n1_p9 + z_n1_p10 + z_n1_p11 + z_n1_p13 + z_n1_p21 + z_n1_p26 + z_n2_p2 + z_n2_p4 + z_n2_p5 + z_n2_p8 + z_n2_p9 + z_n2_p10 + z_n2_p13 + z_n2_p17 + z_n2_p19 + z_n2_p24 + z_n2_p25 + z_n2_p26 + z_n2_p28 + z_n2_p29 + z_n2_p30 + z_n3_p3 + z_n3_p8 + z_n3_p12 + z_n3_p22 + z_n3_p27 + z_n3_p28 + z_n3_p30 <= 1
  cap_12_22: z_n1_p2 + z_n1_p5 + z_n1_p9 + z_n1_p14 + z_n1_p16 + z_n1_p17 + z_n1_p18 + z_n1_p19 + z_n1_p21 + z_n1_p23 + z_n1_p25 + z_n2_p4 + z_n2_p5 + z_n2_p10 + z_n2_p15 + z_n2_p19 + z_n2_p20 + z_n2_p22 + z_n2_p24 + z_n2_p26 + z_n2_p27 + z_n3_p5 + z_n3_p6 + z_n3_p7 + z_n3_p18 + z_n3_p20 + z_n3_p22 + z_n3_p27 + z_n3_p30 <= 1
  cap_22_32: z_n1_p14 + z_n1_p20 + z_n1_p21 + z_n1_p23 + z_n1_p24 + z_n1_p27 + z_n1_p29 + z_n1_p30 + z_n2_p4 + z_n2_p14 + z_n2_p26 + z_n2_p27 + z_n2_p29 + z_n2_p30 + z_n3_p15 + z_n3_p21 + z_n3_p23 + z_n3_p26 <= 1
  cap_03_13: z_n1_p1 + z_n1_p11 + z_n1_p12 + z_n1_p13 + z_n1_p16 + z_n2_p11 + z_n2_p18 + z_n2_p22 + z_n2_p23 + z_n3_p2 + z_n3_p9 + z_n3_p12 + z_n3_p19 + z_n3_p22 + z_n3_p27 + z_n3_p28 <= 1
  cap_13_23: z_n1_p1 + z_n1_p3 + z_n1_p8 + z_n1_p10 + z_n1_p11 + z_n1_p12 + z_n1_p13 + z_n1_p17 + z_n1_p18 + z_n1_p25 + z_n1_p26 + z_n2_p11 + z_n2_p17 + z_n2_p25 + z_n2_p30 + z_n3_p4 + z_n3_p7 + z_n3_p11 + z_n3_p14 + z_n3_p15 + z_n3_p16 + z_n3_p17 + z_n3_p20 + z_n3_p21 + z_n3_p23 + z_n3_p24 + z_n3_p29 + z_n3_p30 <= 1
  cap_23_33: z_n1_p14 + z_n1_p21 + z_n1_p22 + z_n1_p23 + z_n1_p28 + z_n1_p29 + z_n2_p11 + z_n2_p19 + z_n2_p25 + z_n3_p14 + z_n3_p16 + z_n3_p23 + z_n3_p24 <= 1
  cap_00_01: z_n1_p1 + z_n1_p5 + z_n1_p7 + z_n1_p8 + z_n1_p9 + z_n1_p10 + z_n1_p11 + z_n1_p16 + z_n1_p21 + z_n1_p23 + z_n1_p25 + z_n1_p28 + z_n1_p29 + z_n1_p30 + z_n2_p3 + z_n2_p12 + z_n2_p13 + z_n2_p21 + z_n3_p2 + z_n3_p8 + z_n3_p10 + z_n3_p17 <= 1
  cap_01_02: z_n1_p1 + z_n1_p9 + z_n1_p10 + z_n1_p12 + z_n1_p16 + z_n1_p21 + z_n1_p26 + z_n2_p1 + z_n2_p3 + z_n2_p6 + z_n2_p7 + z_n2_p12 + z_n2_p14 + z_n2_p15 + z_n2_p16 + z_n2_p20 + z_n2_p21 + z_n2_p27 + z_n3_p2 + z_n3_p3 + z_n3_p8 + z_n3_p9 + z_n3_p19 + z_n3_p30 <= 1
  cap_02_03: z_n1_p1 + z_n1_p11 + z_n1_p12 + z_n1_p13 + z_n1_p16 + z_n2_p11 + z_n2_p18 + z_n2_p22 + z_n2_p23 + z_n3_p2 + z_n3_p9 + z_n3_p12 + z_n3_p19 + z_n3_p22 + z_n3_p27 + z_n3_p28 <= 1
  cap_10_11: z_n1_p2 + z_n1_p3 + z_n1_p6 + z_n1_p12 + z_n1_p13 + z_n1_p14 + z_n1_p18 + z_n1_p24 + z_n1_p26 + z_n2_p6 + z_n2_p9 + z_n2_p12 + z_n2_p16 + z_n2_p21 + z_n2_p24 + z_n2_p28 + z_n3_p1 + z_n3_p3 + z_n3_p5 + z_n3_p7 + z_n3_p9 + z_n3_p11 + z_n3_p12 + z_n3_p15 + z_n3_p16 + z_n3_p23 + z_n3_p25 + z_n3_p26 + z_n3_p27 + z_n3_p30 <= 1
  cap_11_12: z_n1_p2 + z_n1_p3 + z_n1_p5 + z_n1_p8 + z_n1_p11 + z_n1_p13 + z_n1_p14 + z_n1_p19 + z_n1_p23 + z_n2_p2 + z_n2_p8 + z_n2_p9 + z_n2_p13 + z_n2_p15 + z_n2_p18 + z_n2_p20 + z_n2_p23 + z_n2_p27 + z_n2_p28 + z_n2_p29 + z_n3_p1 + z_n3_p7 + z_n3_p10 + z_n3_p12 + z_n3_p13 + z_n3_p20 + z_n3_p25 + z_n3_p26 + z_n3_p28 <= 1
  cap_12_13: z_n1_p3 + z_n1_p8 + z_n1_p10 + z_n1_p16 + z_n1_p17 + z_n1_p18 + z_n1_p25 + z_n1_p26 + z_n2_p17 + z_n2_p18 + z_n2_p22 + z_n2_p23 + z_n2_p25 + z_n2_p30 + z_n3_p1 + z_n3_p3 + z_n3_p5 + z_n3_p6 + z_n3_p8 + z_n3_p10 + z_n3_p13 + z_n3_p18 + z_n3_p25 + z_n3_p26 <= 1
  cap_20_21: z_n1_p4 + z_n1_p17 + z_n1_p19 + z_n1_p20 + z_n2_p2 + z_n2_p5 + z_n2_p7 + z_n2_p12 + z_n2_p15 + z_n2_p16 + z_n2_p17 + z_n2_p18 + z_n2_p22 + z_n2_p26 + z_n2_p28 + z_n3_p4 + z_n3_p6 + z_n3_p13 + z_n3_p14 + z_n3_p19 + z_n3_p20 + z_n3_p21 + z_n3_p22 + z_n3_p25 + z_n3_p28 <= 1
  cap_21_22: z_n1_p4 + z_n1_p6 + z_n1_p7 + z_n1_p15 + z_n1_p17 + z_n1_p18 + z_n1_p25 + z_n1_p29 + z_n2_p5 + z_n2_p10 + z_n2_p14 + z_n2_p15 + z_n2_p17 + z_n2_p20 + z_n2_p22 + z_n2_p24 + z_n2_p29 + z_n3_p4 + z_n3_p5 + z_n3_p6 + z_n3_p11 + z_n3_p17 + z_n3_p18 + z_n3_p22 + z_n3_p23 + z_n3_p26 + z_n3_p27 + z_n3_p29 <= 1
  cap_22_23: z_n1_p2 + z_n1_p4 + z_n1_p5 + z_n1_p6 + z_n1_p7 + z_n1_p9 + z_n1_p15 + z_n1_p16 + z_n1_p19 + z_n1_p20 + z_n1_p24 + z_n1_p27 + z_n1_p30 + z_n2_p17 + z_n2_p19 + z_n2_p30 + z_n3_p4 + z_n3_p7 + z_n3_p11 + z_n3_p15 + z_n3_p17 + z_n3_p20 + z_n3_p21 + z_n3_p29 + z_n3_p30 <= 1
  cap_30_31: z_n1_p15 + z_n1_p22 + z_n1_p27 + z_n2_p1 + z_n2_p4 + z_n2_p8 + z_n2_p10 + z_n2_p11 + z_n2_p14 + z_n2_p16 + z_n2_p19 + z_n2_p20 + z_n2_p21 + z_n2_p23 + z_n2_p25 + z_n2_p27 + z_n2_p28 + z_n2_p29 + z_n2_p30 + z_n3_p18 + z_n3_p24 + z_n3_p25 + z_n3_p29 <= 1
  cap_31_32: z_n1_p20 + z_n1_p22 + z_n1_p24 + z_n1_p27 + z_n1_p28 + z_n1_p30 + z_n2_p4 + z_n2_p11 + z_n2_p14 + z_n2_p19 + z_n2_p25 + z_n2_p26 + z_n2_p27 + z_n2_p29 + z_n2_p30 + z_n3_p14 + z_n3_p15 + z_n3_p16 + z_n3_p21 + z_n3_p24 + z_n3_p26 <= 1
  cap_32_33: z_n1_p14 + z_n1_p21 + z_n1_p22 + z_n1_p23 + z_n1_p28 + z_n1_p29 + z_n2_p11 + z_n2_p19 + z_n2_p25 + z_n3_p14 + z_n3_p16 + z_n3_p23 + z_n3_p24 <= 1

Binary
  z_n1_p1
  z_n1_p2
  z_n1_p3
  z_n1_p4
  z_n1_p5
  z_n1_p6
  z_n1_p7
  z_n1_p8
  z_n1_p9
  z_n1_p10
  z_n1_p11
  z_n1_p12
  z_n1_p13
  z_n1_p14
  z_n1_p15
  z_n1_p16
  z_n1_p17
  z_n1_p18
  z_n1_p19
  z_n1_p20
  z_n1_p21
  z_n1_p22
  z_n1_p23
  z_n1_p24
  z_n1_p25
  z_n1_p26
  z_n1_p27
  z_n1_p28
  z_n1_p29
  z_n1_p30
  z_n2_p1
  z_n2_p2
  z_n2_p3
  z_n2_p4
  z_n2_p5
  z_n2_p6
  z_n2_p7
  z_n2_p8
  z_n2_p9
  z_n2_p10
  z_n2_p11
  z_n2_p12
  z_n2_p13
  z_n2_p14
  z_n2_p15
  z_n2_p16
  z_n2_p17
  z_n2_p18
  z_n2_p19
  z_n2_p20
  z_n2_p21
  z_n2_p22
  z_n2_p23
  z_n2_p24
  z_n2_p25
  z_n2_p26
  z_n2_p27
  z_n2_p28
  z_n2_p29
  z_n2_p30
  z_n3_p1
  z_n3_p2
  z_n3_p3
  z_n3_p4
  z_n3_p5
  z_n3_p6
  z_n3_p7
  z_n3_p8
  z_n3_p9
  z_n3_p10
  z_n3_p11
  z_n3_p12
  z_n3_p13
  z_n3_p14
  z_n3_p15
  z_n3_p16
  z_n3_p17
  z_n3_p18
  z_n3_p19
  z_n3_p20
  z_n3_p21
  z_n3_p22
  z_n3_p23
  z_n3_p24
  z_n3_p25
  z_n3_p26
  z_n3_p27
  z_n3_p28
  z_n3_p29
  z_n3_p30

End
