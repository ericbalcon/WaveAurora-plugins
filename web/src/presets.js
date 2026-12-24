var FACTORY=[
 mk('Northern lights',function(s){go(s,{key:9,scale:0,chord:1,root:57,breathe:.25,bcyc:16});var r=road('0 -4 3 -2');
  lay(s,0,{tex:V.angels,p1:.3,p2:.25,rate:32,P:r,pamt:24,A:swells(4,.35),depth:.6,G:Sh['Sine'](),g1:.22,atk:1.6,rel:3,lev:1,A2:swells(4,.7),G2:Sh['Triangle']()});
  lay(s,1,{tex:V.cellos,p1:.25,p2:0,rate:32,P:r,pamt:24,A:swells(4,.5,.3),depth:.5,atk:1.2,rel:3,lev:-1,T:swells(4,.3),tamt:.12,G2:swells(8,0),g2:.5});
  lay(s,2,{tex:V.harp,arp:0,p1:.69,p2:.3,rate:32,P:r,pamt:24,A:flat(1),A2:Sh['Tide'](),depth:.7,lev:-5,width:1.5,G:Sh['Triangle'](),g1:.15});
  lay(s,3,{tex:V.wind,p1:.45,p2:.45,rate:64,A:Sh['Tide'](),depth:.7,lev:-12,width:1.7,atk:2,rel:4});
  rack(s,{mode:6,divA:9,fb:32,echo:55,reverb:40,mix:18,flutter:20,noise:0},{machine:1,decay:8,size:.8,mix:.42,lowend:.35,tone:.7});}),
 mk('Cathedral of ice',function(s){go(s,{key:2,scale:0,chord:2,root:62});var r=road('0 -4 -7 -2 0 3 -4 -5');
  lay(s,0,{tex:V.angels,p1:.42,p2:.1,rate:64,P:r,pamt:24,A:swells(8,.4),depth:.7,g1:.25,G:Sh['Sine'](),atk:1,rel:3});
  lay(s,1,{tex:V.monks,p1:.3,p2:.25,rate:64,P:r,pamt:24,A:swells(8,.5),depth:.6,atk:1.2,rel:3,lev:-1});
  lay(s,2,{tex:V.ice,p1:.5,p2:.1,rate:16,P:flat(.5),A:Sh['Tide'](),depth:.6,lev:-8,width:1.8});rack(s,0,{machine:1,decay:12,size:.95,mix:.48,lowend:.35,predelay:.25});}),
 mk('Longship',function(s){go(s,{key:2,scale:1,chord:1,lead:2,root:50,heat:.08});var r=road('0 0 -2 0 3 0 -2 -5');
  lay(s,0,{tex:V.drum,p1:.42,p2:.15,rate:16,A:flat(1),G:Sh['Ramp up'](),g1:.25,lev:5});
  lay(s,1,{tex:V.monks,p1:.45,p2:.6,rate:16,P:r,pamt:24,A:plucks([1,.7,.9,.7,1,.7,.9,.8],-.1),depth:.75,atk:.08,rel:1,G:Sh['Square'](),g1:.2,lev:1});
  lay(s,2,{tex:V.cellos,p1:.55,p2:0,rate:16,P:r,pamt:24,A:gates([1,1,0,1,1,0,1,1,1,1,0,1,1,0,1,0],.8),depth:.8,atk:.03,rel:.5,lev:-2});
  lay(s,3,{tex:V.wind,p1:.6,p2:.3,rate:32,A:Sh['Tide'](),lev:-11,width:1.7});rack(s,0,{machine:1,decay:3.5,size:.8,mix:.26,lowend:.3});}),
 mk('Kulning over the fjord',function(s){go(s,{key:4,scale:0,chord:1,lead:2,root:52,breathe:.15,bcyc:32});
  lay(s,0,{tex:V.kulning,p1:.55,p2:.6,rate:32,A:gates([1,1,0,0,1,1,1,0],.95),depth:1,sm:160,atk:.2,rel:2,lev:-1,G:Sh['Smooth random'](8),g1:.3});
  lay(s,1,{tex:V.cellos,p1:.12,p2:0,rate:32,P:road('0 0 -4 -2'),pamt:24,A:swells(4,.5),depth:.5,atk:2,rel:4,lev:-3});
  lay(s,2,{tex:V.angels,p1:.05,p2:.5,rate:32,P:road('0 0 -4 -2'),pamt:24,A:swells(2,.2),depth:.7,atk:2,rel:4,lev:-6});
  lay(s,3,{tex:V.wind,p1:.35,p2:.55,rate:64,A:Sh['Tide'](),lev:-13,width:1.8});rack(s,{mode:3,divA:9,fb:42,echo:75,mix:30,type:1,width:150,flutter:15,noise:0},{machine:4,decay:9,mix:.45,lowend:.3});}),
 mk('Breath of the glacier',function(s){go(s,{key:0,scale:0,chord:6,lead:2,root:48,breathe:.85,bcyc:16});
  lay(s,0,{tex:V.breath,p1:.02,p2:.15,A:flat(1),lev:0,width:1.6});lay(s,1,{tex:V.angels,p1:.2,p2:.6,rate:64,A:flat(1),P:road('0 0 -4 -4'),pamt:24,G:Sh['Sine'](),g1:.2,atk:2,rel:4,lev:-2});
  lay(s,2,{tex:V.cellos,p1:.08,p2:0,rate:64,P:road('0 0 -4 -4'),pamt:24,A:flat(1),atk:2,rel:4,lev:-2});lay(s,3,{tex:V.ice,p1:.2,p2:.6,A:flat(1),lev:-7,width:1.7});rack(s,0,{machine:3,decay:11,size:.85,a:.25,b:.65,mix:.45,lowend:.35});}),
 mk('Harp under the snow',function(s){go(s,{key:7,scale:3,chord:2,root:55});var r=road('0 -3 -7 -5 0 -3 5 7');
  lay(s,0,{tex:V.harp,arp:14,p1:.69,p2:.35,dym:.3,dyt:.75,rate:32,P:r,pamt:24,A:flat(1),depth:0,lev:1,width:1.5});
  lay(s,1,{tex:V.violins,p1:.15,p2:0,rate:32,P:r,pamt:24,A:swells(4,.2),depth:.8,atk:1.4,rel:2.5,lev:-5});lay(s,2,{tex:V.rain,p1:.12,p2:.2,A:flat(1),lev:-12,width:1.7});rack(s,{mode:2,divA:8,fb:35,echo:60,mix:22,type:1,noise:0},{machine:2,decay:5,mix:.32,lowend:.35});}),
 mk('Aurora arpeggios',function(s){go(s,{key:9,scale:0,chord:5,root:57});var r=road('0 -4 3 -2 5 0 -4 -2');
  lay(s,0,{tex:V.harp,arp:2,p1:.69,p2:.35,rate:32,P:r,pamt:24,A:swells(4,.75),depth:.5,lev:1,width:1.5});lay(s,1,{tex:V.harp,arp:13,p1:.69,p2:.6,dym:.45,dyf:.5,rate:32,A:flat(1),depth:0,lev:-7,width:1.7});
  lay(s,2,{tex:V.cellos,p1:.15,p2:0,rate:32,A:swells(4,.5),depth:.6,atk:1.2,rel:3,lev:-5});lay(s,3,{tex:V.angels,p1:.2,p2:.35,rate:32,A:swells(2,.2),depth:.8,atk:1.5,rel:3,lev:-7});rack(s,{mode:2,divA:8,fb:30,mix:16,type:1,noise:0},{machine:1,decay:6,size:.85,mix:.34,lowend:.3});}),
 mk('Moonlit harp',function(s){go(s,{key:2,scale:0,chord:1,root:50});var r=road('0 -2 -4 -7 0 3 -5 0');
  lay(s,0,{tex:V.harp,arp:76,p1:.56,p2:.2,rate:32,P:r,pamt:24,A:flat(1),depth:0,lev:2,width:1.4});lay(s,1,{tex:V.violins,p1:.1,p2:0,rate:32,A:swells(2,.1),depth:.9,atk:1.8,rel:3,lev:-10});rack(s,0,{machine:1,decay:4.5,size:.8,mix:.3,lowend:.35});}),
 mk('Cascades of light',function(s){go(s,{key:7,scale:3,chord:7,root:55});var r=road('0 -3 5 -5');
  lay(s,0,{tex:V.harp,arp:32,p1:.69,p2:.55,dym:.25,rate:32,P:r,pamt:24,A:flat(1),depth:0,lev:0,width:1.6});lay(s,1,{tex:V.harp,arp:29,p1:.56,p2:.2,rate:32,A:flat(1),depth:0,lev:-4,width:1.1});lay(s,2,{tex:V.angels,p1:.3,p2:.3,rate:32,A:swells(4,.4),depth:.6,atk:1.4,rel:3,lev:-7});rack(s,{mode:3,divA:9,fb:35,mix:18,type:1,noise:0},{machine:3,decay:8,size:.85,a:.2,b:.6,mix:.34,lowend:.3});}),
 mk('Strings in motion',function(s){go(s,{key:4,scale:0,chord:2,root:52});var r=road('0 -4 3 -2 0 -4 5 -5');
  lay(s,0,{tex:V.violins,av:1,arp:78,ar:5,p1:.55,p2:0,rate:32,P:r,pamt:24,A:swells(2,.55),depth:.7,atk:.05,rel:.8,dec:.4,sus:.55,cut:.9,lev:3});lay(s,1,{tex:V.cellos,av:1,arp:54,ar:3,p1:.5,p2:0,rate:32,A:flat(1),depth:0,atk:.05,rel:1,dec:.5,sus:.6,lev:2});
  lay(s,2,{tex:V.cellos,p1:.1,p2:0,rate:32,A:swells(4,.5),depth:.6,atk:1.2,rel:3,lev:-5});lay(s,3,{tex:V.angels,p1:.3,p2:.2,rate:32,A:swells(1,.05),depth:1,atk:1.5,rel:3,lev:-6});rack(s,0,{machine:1,decay:4,size:.85,mix:.3,lowend:.35});}),
 mk('Choir in motion',function(s){go(s,{key:9,scale:1,chord:5,root:57});var r=road('0 -2 3 -4');
  lay(s,0,{tex:V.angels,av:1,arp:101,ar:3,dym:.35,dyt:1,p1:.45,p2:.15,rate:32,P:r,pamt:24,A:flat(1),depth:0,atk:.05,rel:3,dec:.6,sus:.5,lev:1,width:1.6});lay(s,1,{tex:V.angels,p1:.1,p2:.4,rate:32,A:swells(4,.4),depth:.7,atk:1.5,rel:3,lev:-5});lay(s,2,{tex:V.monks,p1:.25,p2:.1,rate:32,A:swells(4,.5),depth:.6,atk:1.2,rel:3,lev:-3});rack(s,{mode:2,divA:8,fb:30,mix:16,type:1,noise:0},{machine:3,decay:9,size:.85,a:.2,b:.6,mix:.4,lowend:.3});}),
 mk('Fiddle on the pass',function(s){go(s,{key:2,scale:0,chord:1,root:50});var r=road('0 -2 -4 0 3 -2 -5 0');
  lay(s,0,{tex:V.fiddle,av:1,arp:58,ar:4,p1:.45,p2:.55,rate:32,P:r,pamt:24,A:flat(1),depth:0,atk:.05,rel:.8,lev:1});lay(s,1,{tex:V.cellos,p1:.15,p2:0,rate:32,A:swells(4,.5),depth:.6,atk:1.2,rel:3,lev:-6});lay(s,2,{tex:V.wind,p1:.3,p2:.35,rate:32,A:Sh['Tide'](),depth:.7,atk:1,rel:3,lev:-14});rack(s,0,{machine:1,decay:4,size:.8,mix:.28,lowend:.35});}),
 mk('Whistle at dusk',function(s){go(s,{key:7,scale:5,chord:1,root:55});var r=road('0 -2 5 0 0 -2 -7 0');
  lay(s,0,{tex:V.flute,av:1,arp:69,ar:4,p1:.3,p2:.5,rate:32,P:r,pamt:24,A:flat(1),depth:0,atk:.05,rel:.9,lev:0,dym:.25,dyt:1});lay(s,1,{tex:V.harp,arp:29,p1:.56,p2:.2,rate:32,A:flat(1),depth:0,lev:-3,width:1.5});lay(s,2,{tex:V.angels,p1:.15,p2:.35,rate:32,A:swells(4,.4),depth:.7,atk:1.5,rel:3,lev:-8});rack(s,0,{machine:1,decay:5,size:.85,mix:.32,lowend:.35});}),
 mk('Horns of the north',function(s){go(s,{key:0,scale:0,chord:2,root:60});var r=road('0 -4 3 -2');
  lay(s,0,{tex:V.horns,p1:.6,p2:.6,rate:32,P:r,pamt:24,A:flat(1),depth:0,atk:.2,rel:1.5,lev:2});lay(s,1,{tex:V.violins,av:1,arp:79,ar:6,p1:.5,p2:0,rate:32,A:flat(1),depth:0,atk:.05,rel:.5,lev:-2});lay(s,2,{tex:V.drum,p1:.45,p2:.2,rate:32,A:flat(1),depth:0,lev:0});rack(s,0,{machine:1,decay:3.5,size:.85,mix:.26,lowend:.3});}),
 mk('Bells under snow',function(s){go(s,{key:4,scale:0,chord:1,root:52});var r=road('0 -4 -2 -5');
  lay(s,0,{tex:V.bells,av:1,arp:21,ar:1,p1:.15,p2:.35,rate:32,P:r,pamt:24,A:flat(1),depth:0,atk:.05,rel:2,lev:0,width:1.4});lay(s,1,{tex:V.bells,av:1,arp:17,ar:5,p1:.85,p2:.45,rate:32,A:flat(1),depth:0,atk:.05,rel:2,lev:-10,width:1.7,dym:.3});lay(s,2,{tex:V.monks,p1:.2,p2:.2,rate:32,A:swells(4,.5),depth:.6,atk:1.5,rel:3,lev:-5});rack(s,0,{machine:1,decay:7,size:.95,mix:.36,lowend:.3});}),
 mk('Felt and frost',function(s){go(s,{key:5,scale:3,chord:5,root:53});var r=road('0 -3 5 -5 0 -3 2 -5');
  lay(s,0,{tex:V.dulcimer,av:1,arp:70,ar:5,p1:.12,p2:.2,vry:.45,rate:32,P:r,pamt:24,A:flat(1),depth:0,atk:.05,rel:1,lev:2,width:1.3});lay(s,1,{tex:V.glass,p1:.1,p2:.2,rate:32,A:swells(4,.4),depth:.7,atk:1.5,rel:3,lev:-8,width:1.5});rack(s,{mode:2,divA:8,fb:25,mix:14,type:1,noise:0},{machine:1,decay:4.5,size:.8,mix:.3,lowend:.35});}),
 mk('Hall of crystal',function(s){go(s,{key:2,scale:4,chord:7,root:62});var r=road('0 2 -3 -5');
  lay(s,0,{tex:V.glass,p1:.3,p2:.25,rate:32,P:r,pamt:24,A:swells(4,.55),depth:.6,atk:1.4,rel:3,lev:0,width:1.6});lay(s,1,{tex:V.glass,av:1,arp:10,ar:4,p1:.05,p2:.1,rate:32,A:flat(1),depth:0,atk:.05,rel:2,lev:-5,width:1.7,dym:.35});lay(s,2,{tex:V.cellos,p1:.1,p2:0,rate:32,A:flat(1),depth:0,atk:1.5,rel:3,lev:-7});rack(s,0,{machine:3,decay:8,size:.9,a:.2,b:.6,mix:.36,lowend:.3});}),
 mk('Longboats at sea',function(s){go(s,{key:2,scale:0,chord:1,root:50});var r=road('0 0 -4 -2');
  lay(s,0,{tex:V.sea,p1:.6,p2:.5,rate:32,P:r,pamt:24,A:flat(1),depth:0,atk:1,rel:3,lev:-2});
  lay(s,1,tune('19 - - - 22 - 24 - 19 - - - 17 - 15 - 14 - - 15 17 - 15 - 12 - - - - - . . 15 - - - 17 - 19 - 22 - - - 19 - 17 - 19 - 17 - 14 - - - 12 - 14 - - - . .',{tex:V.fiddle,p1:.3,p2:.3,rate:32,atk:.06,rel:.8,sm:25,lev:-2,rym:.2,ryd:3}));lay(s,2,{tex:V.horns,p1:.35,p2:.75,rate:32,A:gates([1,0,0,1],.95),depth:1,sm:120,atk:.4,rel:2,lev:0});lay(s,3,{tex:V.drum,p1:.25,p2:.1,rate:32,A:flat(1),depth:0,lev:0});rack(s,0,{machine:1,decay:4,size:.85,mix:.26,lowend:.3});}),
 mk('War drums at dawn',function(s){go(s,{key:0,scale:0,chord:5,lead:2,root:48,heat:.12});var r=road('0 -4 -2 -5');
  lay(s,0,{tex:V.drum,p1:.3,p2:.08,rate:32,A:swells(1,.55,.8),depth:.7,G:Sh['Ramp up'](),g1:.12,lev:4,rym:.25,ryd:4,rys:.9});lay(s,1,{tex:V.cellos,p1:.4,p2:.1,rate:32,P:r,pamt:24,A:swells(4,.3,.6),depth:.8,atk:1,rel:2.5,lev:0,T:Sh['Tide'](),tamt:.12,G2:Sh['Ramp up'](),g2:.6});
  lay(s,2,{tex:V.horns,p1:.35,p2:.7,rate:32,A:swells(2,.05,.75),depth:.95,atk:1,rel:2.5,lev:-3});lay(s,3,{tex:V.monks,p1:.3,p2:.2,rate:32,A:swells(1,.1,.8),depth:.9,atk:1.2,rel:3,lev:-4});rack(s,0,{machine:1,decay:5,size:.9,mix:.32,lowend:.35});}),
 mk('Whispers in the birches',function(s){go(s,{key:11,scale:0,chord:3,lead:2,root:59,breathe:.2,bcyc:8});
  lay(s,0,{tex:V.whisper,p1:.55,p2:.55,rate:16,A:Sh['Smooth random'](8),depth:.6,lev:-11.4,width:2});lay(s,1,{tex:V.violins,p1:.4,p2:.85,rate:32,P:road('0 -4 0 -2'),pamt:24,A:swells(2,.1),depth:.8,atk:1.5,rel:2,lev:-6});
  lay(s,2,{tex:V.angels,p1:.95,p2:.7,rate:32,P:road('0 -4 0 -2'),pamt:24,A:swells(4,0),depth:.9,atk:1,rel:3,lev:-6});lay(s,3,{tex:V.ice,p1:.1,p2:.5,A:flat(1),lev:-9});rack(s,{mode:3,divA:7,fb:55,echo:70,mix:28,type:1,flutter:12,noise:0},{machine:4,decay:7,mix:.42});}),
 mk('Hearth and storm',function(s){go(s,{key:5,scale:3,chord:3,lead:3,root:53});
  lay(s,0,{tex:V.fire,p1:.5,p2:.45,A:flat(1),lev:-7,width:.7});lay(s,1,{tex:V.wind,p1:.75,p2:.4,rate:32,A:Sh['Smooth random'](8),depth:.7,lev:-9,width:2,T:Sh['Sine'](),tamt:.12});
  lay(s,2,{tex:V.monks,p1:.28,p2:.1,rate:64,P:road('0 -3 -7 -5 0 -3 2 -5'),pamt:24,A:swells(8,.4),depth:.6,atk:1,rel:2.5});lay(s,3,{tex:V.harp,arp:65,p1:.56,p2:.15,rate:64,P:road('0 -3 -7 -5 0 -3 2 -5'),pamt:24,A:flat(1),lev:-4,width:1.4});rack(s,0,{machine:0,decay:2.6,size:.7,mix:.3,lowend:.45});}),
 mk('Sunken strings',function(s){go(s,{key:2,scale:0,chord:5,root:50,heat:.15});var r=road('0 -2 -4 -5');
  lay(s,0,{tex:V.cellos,p1:.4,p2:0,rate:32,P:r,pamt:24,A:swells(4,.3,.6),depth:.8,atk:1,rel:2.5,lev:0,T:Sh['Tide'](),tamt:.12});lay(s,1,{tex:V.violins,p1:.45,p2:0,rate:32,P:r,pamt:24,pitch:12,A:swells(2,.05,.7),depth:.9,atk:1.2,rel:2.5,lev:-3,A2:Sh['Ramp up'](),G2:Sh['Ramp up'](),g2:.8});
  lay(s,2,{tex:V.angels,p1:.1,p2:.35,rate:32,P:r,pamt:24,pitch:12,A:swells(1,0,.75),depth:1,atk:1,rel:3,lev:-6});rack(s,0,{machine:1,decay:5,size:.85,mix:.33,lowend:.35});}),
 mk('Throat of the mountain',function(s){go(s,{key:2,scale:5,chord:1,root:50});
  lay(s,0,{tex:V.throat,p1:.45,p2:.25,rate:16,A:flat(1),G:steps([.35,.35,.6,.5,.75,.6,.5,.35,.2,.35,.5,.6,.9,.75,.6,.5]),g1:.5,atk:.6,rel:2});lay(s,1,{tex:V.monks,p1:.1,p2:.7,rate:32,A:swells(2,.5),depth:.6,atk:1.5,rel:3,lev:-4});
  lay(s,2,{tex:V.drum,p1:.15,p2:.1,rate:16,A:flat(1),lev:0});lay(s,3,{tex:V.wind,p1:.3,p2:.75,A:Sh['Tide'](),rate:32,lev:-13,width:1.8});rack(s,0,{machine:1,decay:7,size:.9,mix:.34,lowend:.3});}),
 mk('Ice on the lake',function(s){go(s,{key:6,scale:4,chord:6,root:54});
  lay(s,0,{tex:V.ice,p1:.7,p2:.75,rate:32,P:road('0 0 2 2 -5 -5 -3 -3'),pamt:24,A:flat(1),lev:-8.6,width:1.8});lay(s,1,{tex:V.angels,p1:.02,p2:.75,rate:64,P:road('0 2 -5 -3'),pamt:24,A:swells(4,.1),depth:.8,atk:2.5,rel:5,lev:-5});lay(s,2,{tex:V.wind,p1:.2,p2:.85,rate:64,A:Sh['Tide'](),lev:-14,width:2});rack(s,{mode:6,divA:8,fb:48,echo:75,mix:30,type:1,noise:0},{machine:3,decay:14,size:.9,a:.35,b:.65,mix:.5,lowend:.25});}),
 mk('March of the pines',function(s){go(s,{key:9,scale:0,chord:5,root:57,heat:.12});var r=road('0 3 -4 -2');
  lay(s,0,{tex:V.cellos,p1:.42,p2:0,rate:32,P:r,pamt:24,A:swells(4,.35,.6),depth:.8,atk:1,rel:2.5,lev:0,T:Sh['Tide'](),tamt:.12});lay(s,1,{tex:V.violins,p1:.42,p2:0,rate:32,pitch:12,A:swells(2,.05,.7),depth:.9,atk:1.2,rel:2.5,lev:-4,A2:Sh['Ramp up'](),G2:Sh['Ramp up'](),g2:.7});
  lay(s,2,{tex:V.cellos,p1:.3,p2:0,rate:4,pitch:-12,A:plucks([1,0,.55,0,.8,0,.55,.4],-.25),depth:1,sm:30,atk:.05,rel:.8,lev:4,A2:flat(1)});lay(s,3,{tex:V.angels,p1:.12,p2:.3,rate:32,pitch:12,A:swells(1,0,.75),depth:1,atk:1,rel:3,lev:-6});rack(s,0,{machine:1,decay:5,size:.85,mix:.32,lowend:.35});}),
 mk('The loop sings',function(s){s.inp='Trip in the dark';go(s,{key:9,scale:0,chord:2,lead:2,root:57,dry:.35});
  lay(s,0,{tex:V.input,p1:.5,p2:1,rate:4,G:steps([.1,.5,.9,.4,.7,.2,1,.6]),g1:.5,A:flat(1),tuned:.55,ring:.62,atk:.01,lev:3});lay(s,1,{tex:V.angels,p1:.4,p2:.2,rate:16,P:road('0 0 -4 -2'),pamt:24,A:flat(1),follow:.8,atk:.05,rel:1,lev:-3,G:steps([.1,.5,.9,.4]),g1:.3});rack(s,{mode:2,divA:6,fb:35,mix:20,type:1,noise:0},{machine:1,decay:4,mix:.3,lowend:.3});}),
 mk('Avalanche (turn Morph)',function(s){go(s,{key:0,scale:2,chord:1,lead:2,root:48,heat:.12});
  lay(s,0,{tex:V.drum,p1:.25,p2:.1,rate:16,A:flat(.5),A2:flat(1),G:flat(.5),G2:flat(1),g1:.7,lev:6});lay(s,1,{tex:V.cellos,p1:.3,p2:.1,rate:16,P:road('0 0 1 0'),pamt:24,A:flat(.35),A2:plucks([1,.6,.9,.7,1,.6,.9,.8],-.2),depth:1,G:flat(.5),G2:flat(1),g1:.5,g2:.75,atk:.05,rel:.8,lev:0});
  lay(s,2,{tex:V.monks,p1:.45,p2:.2,rate:16,P:road('0 0 1 0'),pamt:24,A:flat(.1),A2:flat(1),depth:1,G:flat(.5),G2:flat(.9),g2:.8,atk:.3,rel:2,lev:0});lay(s,3,{tex:V.wind,p1:.6,p2:.5,rate:16,A:flat(.5),A2:flat(1),depth:.9,T:flat(.5),T2:flat(.9),tamt:.2,lev:-6,width:2});rack(s,0,{machine:1,decay:5,size:.95,mix:.3,lowend:.3});}),
 mk('Frozen trip',function(s){s.inp='Trip in the dark';go(s,{key:2,scale:0,chord:5,root:50,dry:.75});
  lay(s,0,{tex:V.angels,p1:.25,p2:.35,rate:32,P:road('0 -4 3 -2'),pamt:24,A:swells(4,.3),depth:.7,atk:.8,rel:2,lev:-2,G:Sh['Sine'](),g1:.2});lay(s,1,{tex:V.cellos,p1:.35,p2:0,rate:4,A:plucks([1,0,0,.8,0,0,.9,0]),depth:.9,atk:.02,rel:.4,lev:-3});lay(s,2,{tex:V.whisper,p1:.3,p2:.6,A:flat(1),follow:-.8,lev:-9,width:1.8});rack(s,{mode:2,divA:8,fb:40,mix:20,type:1,noise:0},{machine:1,decay:5,mix:.32,lowend:.3});}),
 mk('Lyre of the north',function(s){s.inp='Lyre arpeggio';go(s,{key:4,scale:0,chord:3,root:52,dry:.8,breathe:.3,bcyc:16});
  lay(s,0,{tex:V.angels,p1:.2,p2:.4,rate:64,P:road('0 -4 3 -2 0 -4 -5 -2'),pamt:24,A:swells(8,.3),depth:.7,atk:1.2,rel:3,lev:-1});lay(s,1,{tex:V.cellos,p1:.2,p2:0,rate:64,A:swells(8,.5),depth:.5,atk:1,rel:3,lev:-2});lay(s,2,{tex:V.ice,p1:.3,p2:.1,A:flat(1),lev:-10,width:1.8});rack(s,0,{machine:3,decay:9,size:.85,a:.2,b:.65,mix:.4,lowend:.35});}),
 mk('Slow filter tide',function(s){go(s,{key:9,scale:0,chord:2,root:57});var r=road('0 -4 -5 3');
  lay(s,0,{tex:V.violins,p1:.85,p2:0,rate:64,P:r,pamt:24,A:flat(1),depth:0,atk:1,rel:2.5,cut:.5,res:.55,lff:.45,lfr:.09,lfs:0,lev:0});lay(s,1,{tex:V.cellos,p1:.7,p2:0,rate:64,A:flat(1),depth:0,atk:1,rel:2.5,cut:.42,res:.45,lff:.4,lfr:.06,lfs:1,lev:0});lay(s,2,{tex:V.angels,p1:.3,p2:.4,rate:64,A:swells(4,.2),depth:.8,atk:1.5,rel:3,lev:-5});rack(s,{mode:3,divA:9,fb:35,mix:16,type:1,noise:0},{machine:1,decay:6,size:.85,mix:.34,lowend:.35});}),
 mk('Sample and hold',function(s){s.inp='Heartbeat';go(s,{key:2,scale:0,chord:1,root:50,dry:.6});
  lay(s,0,{tex:V.cellos,p1:.95,p2:0,rate:32,P:road('0 0 3 -2'),pamt:24,A:flat(1),depth:0,atk:.05,rel:1,cut:.5,res:.8,lff:.7,lfr:4.8,lfs:4,lev:0});lay(s,1,{tex:V.angels,p1:.2,p2:.3,rate:32,A:swells(4,.3),depth:.7,atk:1,rel:2,lev:-3});rack(s,{mode:2,divA:8,fb:45,mix:26,type:1,noise:0},{machine:1,decay:4,mix:.28,lowend:.3});}),
 mk('Plucked chords',function(s){go(s,{key:4,scale:0,chord:5,root:52});var r=road('0 0 -4 -4 3 3 -2 -5');
  lay(s,0,{tex:V.violins,p1:.75,p2:0,rate:16,P:r,pamt:24,A:flat(1),depth:0,atk:.005,dec:.7,sus:0,rel:.6,cut:.68,res:.35,lev:4});lay(s,1,{tex:V.harp,arp:52,p1:.69,p2:.5,rate:16,A:flat(1),depth:0,lev:-2,width:1.5});lay(s,2,{tex:V.drum,p1:.2,p2:.1,rate:16,A:flat(1),lev:0});rack(s,{mode:6,divA:8,fb:40,mix:28,type:1,noise:0},{machine:1,decay:4.5,mix:.32,lowend:.3});}),
 mk('Choir to play (keys)',function(s){go(s,{key:9,scale:1,root:57});lay(s,0,{tex:V.angels,p1:.4,p2:.15,keys:true,rate:16,A:flat(1),depth:0,G:Sh['Sine'](),g1:.12,atk:.35,rel:1.6,lev:0});lay(s,1,{tex:V.monks,p1:.35,p2:.1,keys:true,A:flat(1),depth:0,atk:.4,rel:1.6,lev:-3});rack(s,0,{machine:1,decay:6,size:.85,mix:.36,lowend:.4});}),
 mk('Orchestra to play (keys)',function(s){go(s,{key:9,scale:1,root:57});lay(s,0,{tex:V.violins,p1:.4,p2:0,keys:true,A:flat(1),depth:0,atk:.25,rel:1,lev:0});lay(s,1,{tex:V.cellos,p1:.4,p2:0,keys:true,A:flat(1),depth:0,atk:.2,rel:1,lev:0});lay(s,2,{tex:V.angels,p1:.1,p2:.4,keys:true,A:flat(1),depth:0,atk:1.2,rel:2.5,lev:-8});rack(s,0,{machine:1,decay:3.5,size:.8,mix:.28,lowend:.4});}),
 mk('Harp to play (keys)',function(s){go(s,{key:9,scale:1,root:57});lay(s,0,{tex:V.harp,arp:26,p1:.56,p2:.4,keys:true,A:flat(1),depth:0,atk:.005,rel:2.5,lev:2,width:1.4});lay(s,1,{tex:V.angels,p1:.2,p2:.5,keys:true,A:flat(1),depth:0,atk:1.5,rel:3,lev:-6});rack(s,{mode:2,divA:8,fb:35,echo:60,mix:22,type:1,noise:0},{machine:3,decay:7,a:.25,b:.65,mix:.34});}),
 mk('Empty start',function(s){lay(s,0,{tex:V.angels,A:flat(1),P:flat(.5)});})
];
var TRIM=/*TRIM*/{"Fiddle on the pass":-8.6,"Whistle at dusk":-5.7,"Horns of the north":-5.4,"Bells under snow":1.3,"Felt and frost":-3.3,"Hall of crystal":-2.8,"Longboats at sea":-5}/*ENDTRIM*/;

