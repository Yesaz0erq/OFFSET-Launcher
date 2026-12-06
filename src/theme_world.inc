; Procedural theme illustrations anchored at bottom-right (right, bottom).
; Scales cleanly via [unit] to the Home hero (unit=8), splash sheet, and
; Personalization miniature preview (unit=3).
section '.world' data readable
macro sceneRect x,y,w,h,color {
    db x,y,w,h
    dd color
}

; --- Optimized Minecraft Overworld scene ---
worldScene:
    ; Soft sun halo + warm square Overworld sun.
    sceneRect -14,-20,7,7,28FFD884h
    sceneRect -13,-19,5,5,0FFF7C66Ah
    sceneRect -12,-18,3,3,0FFFFE39Eh
    ; Drifting flat blocky Overworld clouds.
    sceneRect -46,-19,10,2,34FFFFFFh
    sceneRect -43,-20,5,1,24FFFFFFh
    sceneRect -28,-18,8,2,2CFFFFFFh
    sceneRect -8,-15,7,2,24FFFFFFh
    ; Distant snow-capped stony mountain range.
    sceneRect -50,-2,50,2,0FF233B34h
    sceneRect -44,-4,44,2,0FF233B34h
    sceneRect -38,-6,38,2,0FF233B34h
    sceneRect -32,-9,28,3,0FF2A443Dh
    sceneRect -28,-12,18,3,0FF2F4C46h
    sceneRect -25,-15,11,3,0FF3D5C57h
    sceneRect -23,-17,6,2,0FF9BB3B6h
    sceneRect -22,-18,3,1,0FFD8E6E8h
    ; Midground hills, birch tree, oak tree & wildflowers.
    sceneRect -39,-3,39,3,0FF315238h
    sceneRect -33,-5,33,2,0FF365B3Bh
    sceneRect -24,-7,24,2,0FF3B633Fh
    sceneRect -15,-9,15,2,0FF3E6841h
    sceneRect -7,-11,7,2,0FF447044h
    ; Birch tree (left-mid).
    sceneRect -33,-9,1,4,0FFDCD6CCh
    sceneRect -33,-8,1,1,0FF4B4742h
    sceneRect -33,-6,1,1,0FF4B4742h
    sceneRect -36,-12,7,3,0FF6B9E52h
    sceneRect -35,-13,5,1,0FF86BD66h
    ; Classic oak tree (right-mid).
    sceneRect -16,-12,2,6,0FF5A3F2Bh
    sceneRect -15,-12,1,6,0FF473121h
    sceneRect -20,-16,10,4,0FF4C7D3Eh
    sceneRect -19,-17,8,1,0FF6AA351h
    sceneRect -17,-15,4,2,0FF5D9248h
    ; Sparkling Overworld pond + grass edge.
    sceneRect -30,-3,9,2,0FF2E7BA6h
    sceneRect -29,-3,4,1,0FF5BB4DCh
    sceneRect -24,-2,2,1,0FF5BB4DCh
    ; Foreground stepped grass-and-dirt cross section + emerald ore & flowers.
    sceneRect -23,-2,23,2,0FF593D2Bh
    sceneRect -23,-2,8,1,0FF62A844h
    sceneRect -15,-4,15,4,0FF593D2Bh
    sceneRect -15,-4,6,1,0FF6CB84Bh
    sceneRect -9,-6,9,6,0FF523827h
    sceneRect -9,-6,9,1,0FF78C852h
    sceneRect -9,-5,9,1,0FF5AA33Eh
    ; Deepslate corner & gleaming emerald ore block in foreground cliff.
    sceneRect -6,-3,6,3,0FF3D3D3Fh
    sceneRect -5,-2,2,1,0FF4AE379h
    sceneRect -2,-2,1,1,0FF4AE379h
    ; Poppy & dandelion flowers on grass ledge.
    sceneRect -13,-5,1,1,0FFE84848h
    sceneRect -5,-7,1,1,0FFF5D442h
worldSceneEnd:

; --- Create Mod (机械动力) brass & andesite workshop blocks ---
createScene:
    ; Warm lantern aura behind workshop machinery.
    sceneRect -32,-19,26,16,18F0B44Ch
    ; Background gantry girder & vertical shaft.
    sceneRect -46,-17,46,1,0FF594A3Ch
    sceneRect -44,-16,2,16,0FF443930h
    sceneRect -15,-19,2,18,0FF7D807Eh
    sceneRect -14,-19,1,18,0FFA2A6A2h
    ; Horizontal copper fluid pipe + brass flange.
    sceneRect -44,-9,22,2,0FFB56740h
    sceneRect -44,-9,22,1,0FFD28258h
    sceneRect -32,-10,2,4,0FFC98F30h
    ; Andesite & Brass casings along workshop floor.
    sceneRect -48,-3,48,3,0FF3C332Bh
    sceneRect -46,-4,14,4,0FF6B6F6Ch
    sceneRect -45,-3,12,2,0FF555956h
    sceneRect -46,-4,14,1,0FF909590h
    ; Brass gearbox casing (center-right).
    sceneRect -22,-6,14,6,0FFC2882Ch
    sceneRect -21,-5,12,4,0FF5C4226h
    sceneRect -22,-6,14,1,0FFE8B654h
    sceneRect -21,-5,1,1,0FFF5CE74h
    sceneRect -10,-5,1,1,0FFF5CE74h
    sceneRect -21,-2,1,1,0FFF5CE74h
    sceneRect -10,-2,1,1,0FFF5CE74h
    ; Right brass belt housing + flywheel plinth.
    sceneRect -8,-8,8,8,0FF4A3828h
    sceneRect -8,-8,8,1,0FFD89E38h
    sceneRect -7,-7,6,6,0FF36281Dh
    sceneRect -6,-5,4,2,0FFE8B14Bh
createSceneEnd:

; --- Twilight Forest (暮色森林) portal, canopy & Lich spire ---
twilightScene:
    ; Glowing crescent moon in open twilight sky & distant stars.
    sceneRect -28,-20,6,6,26B8F2D5h
    sceneRect -27,-19,4,4,0FFE8F8EEh
    sceneRect -26,-19,3,3,0FF1A223Eh
    sceneRect -44,-18,1,1,99D8F5E8h
    sceneRect -34,-19,1,1,77C0A8FFh
    sceneRect -21,-18,1,1,0AA94F5D0h
    ; Distant Lich Tower silhouette with glowing windows.
    sceneRect -19,-16,6,14,0FF162833h
    sceneRect -20,-17,8,2,0FF1E3642h
    sceneRect -19,-18,2,1,0FF1E3642h
    sceneRect -15,-18,2,1,0FF1E3642h
    sceneRect -17,-14,1,2,0FFF5D678h
    sceneRect -15,-11,1,2,0FFF5D678h
    sceneRect -17,-8,1,2,0FF5CE8B5h
    ; Distant misty twilight hills.
    sceneRect -50,-3,50,3,0FF152C31h
    sceneRect -42,-5,42,2,0FF183338h
    sceneRect -26,-7,26,2,0FF1C3B3Fh
    ; Glowing Twilight Portal pool & rising enchantment beams.
    sceneRect -32,-16,8,13,1EA078FFh
    sceneRect -31,-14,6,11,285CE8D8h
    sceneRect -34,-3,12,3,0FF294A45h
    sceneRect -33,-3,10,2,0FF7E5CE8h
    sceneRect -32,-3,8,1,0FF6BF0DFh
    sceneRect -30,-2,4,1,0FFB094FFh
    ; Massive Twilight Oak & Canopy trees + hanging vines.
    sceneRect -44,-11,2,9,0FF202D2Fh
    sceneRect -49,-15,12,4,0FF1E4C46h
    sceneRect -47,-16,8,1,0FF2E6B60h
    sceneRect -47,-11,1,4,0FF2E6B60h
    sceneRect -39,-11,1,3,0FF2E6B60h
    sceneRect -9,-13,3,11,0FF1B2729h
    sceneRect -14,-17,13,4,0FF1C4742h
    sceneRect -12,-18,9,1,0FF2E6E64h
    sceneRect -12,-13,1,5,0FF2B685Eh
    sceneRect -4,-13,1,4,0FF2B685Eh
    ; Foreground mossy woodland floor.
    sceneRect -50,-1,50,1,0FF142E2Ch
    sceneRect -18,-2,18,2,0FF1D443Eh
    sceneRect -18,-2,18,1,0FF3B8A79h
twilightSceneEnd:

; --- Mekanism (通用机械) Osmium chassis, Fusion reactor & hazard foundation ---
mekanismScene:
    ; Right osmium containment bay & energy conduits.
    sceneRect -48,-4,48,4,0FF15202Bh
    sceneRect -48,-4,48,1,0FF2D4356h
    ; Horizontal Universal Energy Cables pulsing cyan.
    sceneRect -46,-11,24,2,0FF243442h
    sceneRect -46,-10,24,1,0FF2BE0F2h
    sceneRect -40,-7,18,2,0FF243442h
    sceneRect -40,-6,18,1,0FF1CAEC4h
    ; Conduit junction pylon.
    sceneRect -36,-13,4,9,0FF202E3Bh
    sceneRect -35,-12,2,7,0FF2F4457h
    sceneRect -35,-11,2,1,0FF58F2FFh
    sceneRect -35,-7,2,1,0FF4AE379h
    ; Osmium Fusion Reactor / Induction Matrix frame.
    sceneRect -22,-18,18,14,0FF1C2733h
    sceneRect -21,-17,16,12,0FF101924h
    sceneRect -22,-18,18,1,0FF4A647Ah
    sceneRect -22,-5,18,1,0FF4A647Ah
    sceneRect -22,-18,1,14,0FF3B5166h
    sceneRect -5,-18,1,14,0FF3B5166h
    ; Glowing plasma core inside chamber.
    sceneRect -18,-15,10,8,302BE0F2h
    sceneRect -16,-13,6,4,0FF1CBCD4h
    sceneRect -15,-12,4,2,0FF8CF8FFh
    ; Status LED strip on chassis top-right.
    sceneRect -9,-16,1,1,0FF4AE379h
    sceneRect -7,-16,1,1,0FFF5A623h
    ; Industrial amber/charcoal hazard stripe along bottom foundation.
    sceneRect -22,-2,3,2,0FFE5A024h
    sceneRect -16,-2,3,2,0FFE5A024h
    sceneRect -10,-2,3,2,0FFE5A024h
    sceneRect -4,-2,3,2,0FFE5A024h
    ; Side Energy Cube module.
    sceneRect -30,-10,7,6,0FF22303Dh
    sceneRect -29,-9,5,4,0FF13222Eh
    sceneRect -28,-8,3,2,0FF2BE0F2h
mekanismSceneEnd:

; --- Applied Energistics 2 (应用能源) ME Controller, Fluix crystals & bus cables ---
ae2Scene:
    ; Skystone deck base.
    sceneRect -48,-2,48,2,0FF1A1629h
    sceneRect -48,-2,48,1,0FF362D54h
    ; ME Glass/Smart Cable orthogonal channels.
    sceneRect -46,-9,28,1,0FF6B42C2h
    sceneRect -46,-10,28,1,55A97DFFh
    sceneRect -38,-9,1,7,0FF6B42C2h
    sceneRect -26,-14,8,1,0FF5AC8FAh
    sceneRect -26,-14,1,12,0FF5AC8FAh
    ; Glowing channel bus nodes.
    sceneRect -46,-10,2,2,0FFA97DFFh
    sceneRect -38,-10,2,2,0FF70E0FFh
    sceneRect -26,-15,2,2,0FF70E0FFh
    ; Fluix & Certus Quartz Crystal Cluster rising on skystone plinth.
    sceneRect -36,-4,10,2,0FF26203Bh
    sceneRect -34,-11,2,7,0FF8559E6h
    sceneRect -33,-12,1,8,0FFC0A6FFh
    sceneRect -31,-14,2,10,0FF4DB8E8h
    sceneRect -30,-15,1,11,0FFA8ECFFh
    sceneRect -28,-9,2,5,0FF7D4FD9h
    ; ME Controller luminous matrix cube.
    sceneRect -19,-16,12,12,0FF221D33h
    sceneRect -18,-15,10,10,0FF151124h
    sceneRect -19,-16,12,1,0FF52447Ah
    sceneRect -19,-5,12,1,0FF52447Ah
    ; Fluix & Certus active face traces inside ME Controller.
    sceneRect -17,-14,8,8,28A97DFFh
    sceneRect -17,-11,8,2,0FFA97DFFh
    sceneRect -14,-14,2,8,0FF6EDBFFh
    sceneRect -14,-11,2,2,0FFFFFFFFh
    ; ME Drive rack on far right with storage cell LEDs.
    sceneRect -6,-14,5,12,0FF241E38h
    sceneRect -5,-13,3,10,0FF171326h
    sceneRect -4,-12,2,1,0FF4AE379h
    sceneRect -4,-10,2,1,0FF4AE379h
    sceneRect -4,-8,2,1,0FF6EDBFFh
    sceneRect -4,-6,2,1,0FFA97DFFh
    sceneRect -4,-4,2,1,0FF4AE379h
ae2SceneEnd:

section '.worldc' code readable executable

; Generic table-driven pixel-block scene drawer anchored at (right, bottom).
proc DrawSceneTable uses ebx esi edi,tableStart,tableEnd,right,bottom,unit,opacity
    locals
        x dd ?
        y dd ?
        w dd ?
        h dd ?
    endl
    mov esi,[tableStart]
.next:
    cmp esi,[tableEnd]
    jae .done
    movsx eax,byte [esi]
    imul eax,[unit]
    add eax,[right]
    mov [x],eax
    movsx eax,byte [esi+1]
    imul eax,[unit]
    add eax,[bottom]
    mov [y],eax
    movzx eax,byte [esi+2]
    imul eax,[unit]
    mov [w],eax
    movzx eax,byte [esi+3]
    imul eax,[unit]
    mov [h],eax
    ; Combine entry's own alpha with caller [opacity] (0..255).
    mov eax,dword [esi+4]
    mov edx,eax
    shr edx,24
    imul edx,[opacity]
    shr edx,8
    stdcall WithAlpha,eax,edx
    stdcall FillRR,[x],[y],[w],[h],0,eax
    add esi,8
    jmp .next
.done:
    ret
endp

; Draw a Create-mod brass cogwheel at (cx, cy) with outer radius [rad].
proc DrawCogwheel uses ebx esi edi,cx_,cy_,rad,colRim,colHub,opacity
    locals
        rIn dd ?
        rHub dd ?
        tooth dd ?
        t2 dd ?
        px dd ?
        py dd ?
    endl
    mov eax,[rad]
    cmp eax,4
    jb .done
    mov edx,eax
    shr edx,2
    cmp edx,2
    jae @f
    mov edx,2
@@:
    mov [tooth],edx
    mov ecx,edx
    shl ecx,1
    mov [t2],ecx
    ; 4 cardinal gear teeth (N, S, E, W)
    stdcall WithAlpha,[colRim],[opacity]
    mov ebx,eax
    ; Top tooth
    mov eax,[cx_]
    sub eax,[tooth]
    mov ecx,[cy_]
    sub ecx,[rad]
    sub ecx,[tooth]
    stdcall FillRR,eax,ecx,[t2],[t2],0,ebx
    ; Bottom tooth
    mov eax,[cx_]
    sub eax,[tooth]
    mov ecx,[cy_]
    add ecx,[rad]
    sub ecx,[tooth]
    stdcall FillRR,eax,ecx,[t2],[t2],0,ebx
    ; Left tooth
    mov eax,[cx_]
    sub eax,[rad]
    sub eax,[tooth]
    mov ecx,[cy_]
    sub ecx,[tooth]
    stdcall FillRR,eax,ecx,[t2],[t2],0,ebx
    ; Right tooth
    mov eax,[cx_]
    add eax,[rad]
    sub eax,[tooth]
    mov ecx,[cy_]
    sub ecx,[tooth]
    stdcall FillRR,eax,ecx,[t2],[t2],0,ebx
    ; 4 diagonal gear teeth (~0.707 * rad)
    mov eax,[rad]
    imul eax,71
    mov ecx,100
    xor edx,edx
    div ecx
    mov esi,eax
    ; Top-left
    mov eax,[cx_]
    sub eax,esi
    sub eax,[tooth]
    mov ecx,[cy_]
    sub ecx,esi
    sub ecx,[tooth]
    stdcall FillRR,eax,ecx,[t2],[t2],0,ebx
    ; Top-right
    mov eax,[cx_]
    add eax,esi
    sub eax,[tooth]
    mov ecx,[cy_]
    sub ecx,esi
    sub ecx,[tooth]
    stdcall FillRR,eax,ecx,[t2],[t2],0,ebx
    ; Bottom-left
    mov eax,[cx_]
    sub eax,esi
    sub eax,[tooth]
    mov ecx,[cy_]
    add ecx,esi
    sub ecx,[tooth]
    stdcall FillRR,eax,ecx,[t2],[t2],0,ebx
    ; Bottom-right
    mov eax,[cx_]
    add eax,esi
    sub eax,[tooth]
    mov ecx,[cy_]
    add ecx,esi
    sub ecx,[tooth]
    stdcall FillRR,eax,ecx,[t2],[t2],0,ebx
    ; Outer brass rim + recessed wheel body + spokes + axle hub.
    stdcall FillCircle,[cx_],[cy_],[rad],ebx
    mov eax,[rad]
    imul eax,72
    mov ecx,100
    xor edx,edx
    div ecx
    mov [rIn],eax
    stdcall WithAlpha,[colHub],[opacity]
    stdcall FillCircle,[cx_],[cy_],[rIn],eax
    ; Cross spokes
    mov eax,[cx_]
    sub eax,[rIn]
    mov ecx,[cx_]
    add ecx,[rIn]
    stdcall LineA,eax,[cy_],ecx,[cy_],ebx,20
    mov eax,[cy_]
    sub eax,[rIn]
    mov ecx,[cy_]
    add ecx,[rIn]
    stdcall LineA,[cx_],eax,[cx_],ecx,ebx,20
    ; Inner brass collar & andesite shaft square
    mov eax,[rad]
    imul eax,36
    mov ecx,100
    xor edx,edx
    div ecx
    mov [rHub],eax
    stdcall FillCircle,[cx_],[cy_],[rHub],ebx
    mov eax,[rHub]
    shr eax,1
    cmp eax,2
    jae @f
    mov eax,2
@@:
    mov ecx,eax
    shl ecx,1
    mov edx,[cx_]
    sub edx,eax
    mov esi,[cy_]
    sub esi,eax
    stdcall WithAlpha,0FF4B4F4Ch,[opacity]
    stdcall FillRR,edx,esi,ecx,ecx,0,eax
.done:
    ret
endp

; Draw a glowing firefly / plasma mote (soft halo + bright core).
proc DrawGlowOrb,cx_,cy_,r,colHalo,colCore,opacity
    mov eax,[opacity]
    imul eax,70
    shr eax,8
    stdcall WithAlpha,[colHalo],eax
    mov ecx,[r]
    shl ecx,1
    stdcall FillCircle,[cx_],[cy_],ecx,eax
    stdcall WithAlpha,[colCore],[opacity]
    stdcall FillCircle,[cx_],[cy_],[r],eax
    ret
endp

; Backwards-compatible name for Minecraft world artwork.
proc DrawWorldScene,right,bottom,unit,opacity
    stdcall DrawSceneTable,worldScene,worldSceneEnd,[right],[bottom],[unit],[opacity]
    ret
endp

; Master theme scene dispatcher used by Hero, Splash, and Personalization Preview.
proc DrawThemeScene uses ebx esi edi,right,bottom,unit,opacity
    mov eax,[themeStyle]
    cmp eax,STYLE_CREATE
    je .create
    cmp eax,STYLE_TWILIGHT
    je .twilight
    cmp eax,STYLE_MEKANISM
    je .mekanism
    cmp eax,STYLE_AE2
    je .ae2
    ; Default / STYLE_MINECRAFT: upgraded layered Overworld scene.
    stdcall DrawSceneTable,worldScene,worldSceneEnd,[right],[bottom],[unit],[opacity]
    ret
.create:
    ; Workshop architecture + interlocking brass & copper cogwheels.
    stdcall DrawSceneTable,createScene,createSceneEnd,[right],[bottom],[unit],[opacity]
    ; Large brass cogwheel at (-14, -12), radius = 4.5*unit
    mov eax,-14
    imul eax,[unit]
    add eax,[right]
    mov ebx,eax
    mov eax,-12
    imul eax,[unit]
    add eax,[bottom]
    mov esi,eax
    mov eax,[unit]
    imul eax,9
    shr eax,1
    stdcall DrawCogwheel,ebx,esi,eax,0FFE2AC46h,0FF3B2A1Dh,[opacity]
    ; Meshing small brass cogwheel at (-23, -8), radius = 3*unit
    mov eax,-23
    imul eax,[unit]
    add eax,[right]
    mov ebx,eax
    mov eax,-8
    imul eax,[unit]
    add eax,[bottom]
    mov esi,eax
    mov eax,[unit]
    imul eax,3
    stdcall DrawCogwheel,ebx,esi,eax,0FFC88D30h,0FF34261Ah,[opacity]
    ; Upper copper flywheel at (-34, -12), radius = 3.5*unit
    mov eax,-34
    imul eax,[unit]
    add eax,[right]
    mov ebx,eax
    mov eax,-12
    imul eax,[unit]
    add eax,[bottom]
    mov esi,eax
    mov eax,[unit]
    imul eax,7
    shr eax,1
    stdcall DrawCogwheel,ebx,esi,eax,0FFCC774Bh,0FF2E2219h,[opacity]
    ret
.twilight:
    ; Eternal twilight canopy, portal, Lich tower & drifting fireflies.
    stdcall DrawSceneTable,twilightScene,twilightSceneEnd,[right],[bottom],[unit],[opacity]
    mov edx,[unit]
    shr edx,2
    cmp edx,1
    jae @f
    mov edx,1
@@:
    mov edi,edx
    ; 5 glowing fireflies across canopy and portal
    mov eax,-37
    imul eax,[unit]
    add eax,[right]
    mov ebx,eax
    mov eax,-13
    imul eax,[unit]
    add eax,[bottom]
    stdcall DrawGlowOrb,ebx,eax,edi,0FF5CE8B5h,0FFE6FFF2h,[opacity]
    mov eax,-28
    imul eax,[unit]
    add eax,[right]
    mov ebx,eax
    mov eax,-9
    imul eax,[unit]
    add eax,[bottom]
    stdcall DrawGlowOrb,ebx,eax,edi,0FFA685FFh,0FFF0E8FFh,[opacity]
    mov eax,-23
    imul eax,[unit]
    add eax,[right]
    mov ebx,eax
    mov eax,-12
    imul eax,[unit]
    add eax,[bottom]
    stdcall DrawGlowOrb,ebx,eax,edi,0FF6BF0B8h,0FFE8FFF4h,[opacity]
    mov eax,-12
    imul eax,[unit]
    add eax,[right]
    mov ebx,eax
    mov eax,-7
    imul eax,[unit]
    add eax,[bottom]
    stdcall DrawGlowOrb,ebx,eax,edi,0FF5CE8B5h,0FFE6FFF2h,[opacity]
    mov eax,-5
    imul eax,[unit]
    add eax,[right]
    mov ebx,eax
    mov eax,-14
    imul eax,[unit]
    add eax,[bottom]
    stdcall DrawGlowOrb,ebx,eax,edi,0FF9CF578h,0FFF6FFE8h,[opacity]
    ret
.mekanism:
    ; Osmium reactor chassis, cables, hazard foundation & containment plasma rings.
    stdcall DrawSceneTable,mekanismScene,mekanismSceneEnd,[right],[bottom],[unit],[opacity]
    mov eax,-13
    imul eax,[unit]
    add eax,[right]
    mov ebx,eax
    mov eax,-11
    imul eax,[unit]
    add eax,[bottom]
    mov esi,eax
    mov edi,[unit]
    imul edi,5
    stdcall WithAlpha,0FF2BE0F2h,[opacity]
    stdcall ArcA,ebx,esi,edi,-40,250,eax,18,0
    mov edi,[unit]
    imul edi,7
    shr edi,1
    stdcall WithAlpha,0FF8CF8FFh,[opacity]
    stdcall ArcA,ebx,esi,edi,120,210,eax,14,0
    ret
.ae2:
    ; ME Controller, Fluix/Certus crystal cluster, ME Drive & luminous channel glow.
    stdcall DrawSceneTable,ae2Scene,ae2SceneEnd,[right],[bottom],[unit],[opacity]
    mov eax,-13
    imul eax,[unit]
    add eax,[right]
    mov ebx,eax
    mov eax,-10
    imul eax,[unit]
    add eax,[bottom]
    mov esi,eax
    mov edx,[unit]
    shr edx,1
    cmp edx,2
    jae @f
    mov edx,2
@@:
    stdcall DrawGlowOrb,ebx,esi,edx,0FFA97DFFh,0FFFFFFFFh,[opacity]
    ; Subtle Certus spatial ring around ME Controller
    mov edi,[unit]
    imul edi,11
    shr edi,1
    mov edx,[opacity]
    imul edx,140
    shr edx,8
    stdcall WithAlpha,0FF6EDBFFh,edx
    stdcall ArcA,ebx,esi,edi,0,360,eax,12,1
    ret
endp
