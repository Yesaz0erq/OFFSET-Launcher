; Original native Chinese name -> English search index (PCL-CE inspired).
; Supports Traditional->Simplified, Pinyin/initials, multi-token AND match,
; longest-common-substring fuzzy similarity, Modrinth URL paste, and top-hit boost.
section '.cndata' data readable writeable
include 'mod_aliases_data.inc'
align 4
cnMatched dd 0
cnMatchedId dd 0
cnTokCount dd 0
cnSeparator db ' / ',0
cnMrHost db 'modrinth.com/',0
cnMrMod db 'mod/',0
cnMrPack db 'modpack/',0
cnMrProj db 'project/',0
cnMrPlugin db 'plugin/',0
cnInput rw 512
cnMapped rw 512
cnNormal rw 512
cnTokBuf rw 512
cnTokPtrs rd 8
cnTokLens rd 8
cnTitleBuffer rb 320
cnSwapBuf rb MP_SIZE

section '.cncode' code readable executable

; Normalize a UTF-8 string -> simplified Chinese, half-width ASCII lowercase,
; stripping punctuation and whitespace. Returns WCHAR length in EAX.
proc CnNormalize uses ebx esi edi,source,destination
    invoke MultiByteToWideChar,65001,8,[source],-1,cnInput,512
    test eax,eax
    jz .bad
    invoke LCMapStringW,0804h,02000000h,cnInput,-1,cnMapped,512
    test eax,eax
    jz .bad
    mov esi,cnMapped
    mov edi,[destination]
.loop:
    lodsw
    test ax,ax
    jz .finished
    cmp ax,0FF01h
    jb .space
    cmp ax,0FF5Eh
    ja .space
    sub ax,0FEE0h
.space:
    cmp ax,32
    jbe .loop
    cmp ax,03000h
    jb .ascii
    cmp ax,0303Fh
    jbe .loop
.ascii:
    cmp ax,128
    jae .copy
    cmp ax,'0'
    jb .loop
    cmp ax,'9'
    jbe .copy
    cmp ax,'A'
    jb .loop
    cmp ax,'Z'
    ja .lower
    add ax,32
    jmp .copy
.lower:
    cmp ax,'a'
    jb .loop
    cmp ax,'z'
    ja .loop
.copy:
    stosw
    jmp .loop
.finished:
    mov word [edi],0
    mov eax,edi
    sub eax,[destination]
    shr eax,1
    ret
.bad:
    mov edi,[destination]
    mov word [edi],0
    xor eax,eax
    ret
endp

; Split cnMapped into up to 8 space-separated normalized tokens in cnTokBuf.
; Must be called right after CnNormalize (which populated cnMapped).
proc CnSplitTokens uses ebx esi edi
    mov [cnTokCount],0
    mov esi,cnMapped
    mov edi,cnTokBuf
.skipSep:
    mov ax,[esi]
    test ax,ax
    jz .done
    cmp ax,32
    jbe .advSep
    cmp ax,03000h
    je .advSep
    cmp ax,0FF0Ch ; fullwidth comma
    je .advSep
    cmp ax,','
    je .advSep
    cmp ax,'/'
    je .advSep
    jmp .startTok
.advSep:
    add esi,2
    jmp .skipSep
.startTok:
    mov ebx,[cnTokCount]
    cmp ebx,8
    jae .done
    mov [cnTokPtrs+ebx*4],edi
    xor ecx,ecx
.readTok:
    mov ax,[esi]
    test ax,ax
    jz .endTok
    cmp ax,32
    jbe .endTok
    cmp ax,03000h
    je .endTok
    cmp ax,0FF0Ch
    je .endTok
    cmp ax,','
    je .endTok
    cmp ax,'/'
    je .endTok
    add esi,2
    cmp ax,0FF01h
    jb .tAscii
    cmp ax,0FF5Eh
    ja .tAscii
    sub ax,0FEE0h
.tAscii:
    cmp ax,03001h
    jb .tLow
    cmp ax,0303Fh
    jbe .readTok
.tLow:
    cmp ax,128
    jae .tKeep
    cmp ax,'0'
    jb .readTok
    cmp ax,'9'
    jbe .tKeep
    cmp ax,'A'
    jb .readTok
    cmp ax,'Z'
    ja .tLower
    add ax,32
    jmp .tKeep
.tLower:
    cmp ax,'a'
    jb .readTok
    cmp ax,'z'
    ja .readTok
.tKeep:
    stosw
    inc ecx
    jmp .readTok
.endTok:
    test ecx,ecx
    jz .skipSep
    mov word [edi],0
    add edi,2
    mov ebx,[cnTokCount]
    mov [cnTokLens+ebx*4],ecx
    inc [cnTokCount]
    jmp .skipSep
.done:
    mov eax,[cnTokCount]
    ret
endp

; UTF-16 substring test; empty needles are never matches.
proc CnContains uses ebx esi edi,haystack,needle
    mov esi,[haystack]
    mov ebx,[needle]
    cmp word [ebx],0
    je .no
.outer:
    cmp word [esi],0
    je .no
    mov edi,esi
    mov ecx,ebx
.inner:
    mov ax,[ecx]
    test ax,ax
    jz .yes
    cmp ax,[edi]
    jne .next
    add ecx,2
    add edi,2
    jmp .inner
.next:
    add esi,2
    jmp .outer
.yes:
    mov eax,1
    ret
.no:
    xor eax,eax
    ret
endp

; UTF-16 prefix test.
proc CnStartsWith uses esi edi,haystack,needle
    mov esi,[haystack]
    mov edi,[needle]
    cmp word [edi],0
    je .no
.loop:
    mov ax,[edi]
    test ax,ax
    jz .yes
    cmp ax,[esi]
    jne .no
    add esi,2
    add edi,2
    jmp .loop
.yes:
    mov eax,1
    ret
.no:
    xor eax,eax
    ret
endp

; Returns 1 if ALL space-separated tokens in cnTokPtrs appear inside haystack.
proc CnAllTokensIn uses ebx esi,haystack
    cmp [cnTokCount],0
    je .no
    xor ebx,ebx
.loop:
    cmp ebx,[cnTokCount]
    jae .yes
    stdcall CnContains,[haystack],dword [cnTokPtrs+ebx*4]
    test eax,eax
    jz .no
    inc ebx
    jmp .loop
.yes:
    mov eax,1
    ret
.no:
    xor eax,eax
    ret
endp

; PCL-CE inspired longest-common-substring + proximity fuzzy similarity.
; Returns integer score (0..10000). Handles omitted/swapped characters cleanly.
proc CnSimilarity uses ebx esi edi,srcW,srcLen,qW,qLen
    locals
        qp dd ?
        spPos dd ?
        lenMax dd ?
        spMax dd ?
        lenSum dd ?
        used rb 128
    endl
    mov eax,[srcLen]
    test eax,eax
    jz .zero
    cmp eax,128
    ja .zero
    mov eax,[qLen]
    cmp eax,2
    jb .zero
    lea edi,[used]
    xor eax,eax
    mov ecx,32
    rep stosd
    mov [qp],0
    mov [lenSum],0
.qLoop:
    mov eax,[qp]
    cmp eax,[qLen]
    jae .finish
    mov [lenMax],0
    mov [spMax],0
    mov [spPos],0
.sLoop:
    mov eax,[spPos]
    cmp eax,[srcLen]
    jae .afterScan
    cmp byte [used+eax],0
    jne .nextSp
    xor ecx,ecx
.matchRun:
    mov edx,[qp]
    add edx,ecx
    cmp edx,[qLen]
    jae .runEnd
    mov ebx,[spPos]
    add ebx,ecx
    cmp ebx,[srcLen]
    jae .runEnd
    cmp byte [used+ebx],0
    jne .runEnd
    mov esi,[qW]
    mov ax,[esi+edx*2]
    mov edi,[srcW]
    cmp ax,[edi+ebx*2]
    jne .runEnd
    inc ecx
    jmp .matchRun
.runEnd:
    cmp ecx,[lenMax]
    jbe .stepSp
    mov [lenMax],ecx
    mov eax,[spPos]
    mov [spMax],eax
.stepSp:
    test ecx,ecx
    jz .nextSp
    add [spPos],ecx
    jmp .sLoop
.nextSp:
    inc [spPos]
    jmp .sLoop
.afterScan:
    mov ecx,[lenMax]
    test ecx,ecx
    jz .stepQ
    ; Mark matched characters as consumed in source.
    lea edi,[used]
    add edi,[spMax]
    xor edx,edx
.mark:
    mov byte [edi+edx],1
    inc edx
    cmp edx,ecx
    jb .mark
    ; Weight = (L*L*18 + L*10) * (100 + 30*max(0, 3 - |qp - spMax|)) / 100
    mov eax,ecx
    imul eax,ecx
    imul eax,18
    mov edx,ecx
    imul edx,10
    add eax,edx
    mov ebx,[qp]
    sub ebx,[spMax]
    jns .absDone
    neg ebx
.absDone:
    mov edx,3
    sub edx,ebx
    jns .proxPos
    xor edx,edx
.proxPos:
    imul edx,30
    add edx,100
    imul eax,edx
    xor edx,edx
    mov ebx,100
    div ebx
    add [lenSum],eax
    add [qp],ecx
    jmp .qLoop
.stepQ:
    inc [qp]
    jmp .qLoop
.finish:
    ; Normalize: lenSum * 100 / (qLen * (srcLen + 8)) * 10
    mov eax,[lenSum]
    test eax,eax
    jz .zero
    imul eax,1000
    mov ecx,[srcLen]
    add ecx,8
    imul ecx,[qLen]
    xor edx,edx
    div ecx
    ret
.zero:
    xor eax,eax
    ret
endp

; PCL-CE inspired Modrinth URL paste detector.
; Accepts https://modrinth.com/mod/<slug>, modrinth.com/modpack/<slug>,
; modrinth.com/project/<id>, etc. Strips query/fragment/whitespace.
; Returns 1 and writes slug/id to destA, or 0 if not a Modrinth link.
proc CnExtractModrinthSlug uses ebx esi edi,sourceA,destA,cap
    mov esi,[sourceA]
    mov edi,[destA]
    cmp [cap],4
    jb .no
    mov byte [edi],0
.trimLead:
    mov al,[esi]
    test al,al
    jz .no
    cmp al,32
    jbe .advLead
    jmp .findHost
.advLead:
    inc esi
    jmp .trimLead
.findHost:
    ; Case-insensitive scan for "modrinth.com/" near start (after optional http(s)://www.)
    mov ebx,esi
.scanHost:
    mov al,[ebx]
    test al,al
    jz .no
    cmp al,32
    jbe .no
    stdcall PkPrefixI,ebx,cnMrHost
    test eax,eax
    jnz .afterHost
    inc ebx
    mov eax,ebx
    sub eax,esi
    cmp eax,20
    jb .scanHost
    jmp .no
.afterHost:
    add ebx,13 ; skip "modrinth.com/"
    ; Skip known category prefix: mod/, modpack/, project/, plugin/
    stdcall PkPrefixI,ebx,cnMrMod
    test eax,eax
    jz .chkPack
    add ebx,4
    jmp .copySlug
.chkPack:
    stdcall PkPrefixI,ebx,cnMrPack
    test eax,eax
    jz .chkProj
    add ebx,8
    jmp .copySlug
.chkProj:
    stdcall PkPrefixI,ebx,cnMrProj
    test eax,eax
    jz .chkPlug
    add ebx,8
    jmp .copySlug
.chkPlug:
    stdcall PkPrefixI,ebx,cnMrPlugin
    test eax,eax
    jz .no
    add ebx,7
.copySlug:
    mov esi,ebx
    xor ecx,ecx
    mov edx,[cap]
    dec edx
.slugLoop:
    mov al,[esi]
    test al,al
    jz .slugEnd
    cmp al,'/'
    je .slugEnd
    cmp al,'?'
    je .slugEnd
    cmp al,'#'
    je .slugEnd
    cmp al,32
    jbe .slugEnd
    cmp ecx,edx
    jae .no
    ; Only allow valid Modrinth slug/ID chars: A-Z a-z 0-9 - _ .
    cmp al,'0'
    jb .sym
    cmp al,'9'
    jbe .okChar
    cmp al,'A'
    jb .sym
    cmp al,'Z'
    jbe .okChar
    cmp al,'a'
    jb .sym
    cmp al,'z'
    jbe .okChar
.sym:
    cmp al,'-'
    je .okChar
    cmp al,'_'
    je .okChar
    cmp al,'.'
    jne .no
.okChar:
    mov [edi+ecx],al
    inc ecx
    inc esi
    jmp .slugLoop
.slugEnd:
    test ecx,ecx
    jz .no
    mov byte [edi+ecx],0
    ; Ensure no second unrelated word follows after whitespace
.checkTail:
    mov al,[esi]
    test al,al
    jz .yes
    cmp al,32
    jbe .tailSpace
    ; allow trailing path/query inside same URL token
    inc esi
    jmp .checkTail
.tailSpace:
    inc esi
    mov al,[esi]
    test al,al
    jz .yes
    cmp al,32
    jbe .tailSpace
    jmp .no
.yes:
    mov eax,1
    ret
.no:
    mov eax,[destA]
    mov byte [eax],0
    xor eax,eax
    ret
endp

; Resolve Chinese/Pinyin/multi-token/fuzzy query -> best English query + matched ID.
; Unknown and blank queries fall through unchanged to the provider.
proc CnResolve uses ebx esi edi,source
    locals
        length dd ?
        score dd ?
        best dd ?
        bestId dd ?
        curScore dd ?
    endl
    mov [cnMatched],0
    mov [cnMatchedId],0
    mov eax,[source]
    mov [best],eax
    mov [bestId],0
    mov [score],0
    stdcall CnNormalize,[source],cnNormal
    test eax,eax
    jz .done
    mov [length],eax
    stdcall CnSplitTokens
    mov esi,cnAliasTable
    mov edi,CN_ALIAS_COUNT
.loop:
    cmp [modCancel],0
    jne .cancel
    ; Tier 4: Exact normalized match (also handles 1-char names like 钠/锂/玉).
    invoke lstrcmpiW,cnNormal,dword [esi]
    test eax,eax
    jz .exact
    cmp [length],2
    jb .next
    cmp dword [esi+4],2
    jb .next
    mov [curScore],0
    ; Tier 3: All space-separated query tokens contained in alias (PCL-CE absoluteRight).
    stdcall CnAllTokensIn,dword [esi]
    test eax,eax
    jz .tryFuzzy
    mov eax,50000
    sub eax,dword [esi+4]
    mov [curScore],eax
    stdcall CnStartsWith,dword [esi],cnNormal
    test eax,eax
    jz .compare
    add [curScore],5000
    jmp .compare
.tryFuzzy:
    ; Tier 2: Longest-common-substring + proximity fuzzy similarity (handles typos/omissions).
    stdcall CnSimilarity,dword [esi],dword [esi+4],cnNormal,[length]
    cmp eax,180
    jb .next
    add eax,10000
    mov [curScore],eax
.compare:
    mov eax,[curScore]
    cmp eax,[score]
    jle .next
    mov [score],eax
    mov eax,[esi+8]
    mov [best],eax
    mov eax,[esi+12]
    mov [bestId],eax
    mov [cnMatched],1
.next:
    add esi,16
    dec edi
    jnz .loop
    mov eax,[bestId]
    mov [cnMatchedId],eax
    jmp .done
.exact:
    mov eax,[esi+8]
    mov [best],eax
    mov eax,[esi+12]
    mov [cnMatchedId],eax
    mov [cnMatched],1
.done:
    mov eax,[best]
    ret
.cancel:
    mov [cnMatched],0
    mov [cnMatchedId],0
    mov eax,[source]
    ret
endp

; Add the known Chinese name to a verified Modrinth project (by ID or slug).
; Retains the original English title as "中文名 / English Title".
proc CnDecorateTitle uses ebx esi edi,record,slugA
    mov ebx,[record]
if defined uiLang
    cmp [uiLang],0
    je .lookup
end if
    cmp [cnMatched],0
    je .done
.lookup:
    mov esi,cnProjectTable
    mov edi,CN_PROJECT_COUNT
.loop:
    invoke lstrcmpA,ebx,dword [esi]
    test eax,eax
    jz .found
    add esi,8
    dec edi
    jnz .loop
    ; Fallback: check verified slug table if caller passed slug.
    cmp [slugA],0
    je .done
    mov esi,cnSlugTable
    mov edi,CN_SLUG_COUNT
.slugLoop:
    invoke lstrcmpiA,[slugA],dword [esi]
    test eax,eax
    jz .found
    add esi,8
    dec edi
    jnz .slugLoop
    ret
.found:
    lea eax,[ebx+MP_TITLE]
    invoke lstrcmpiA,eax,dword [esi+4]
    test eax,eax
    jz .done
    invoke lstrlenA,dword [esi+4]
    push eax
    lea eax,[ebx+MP_TITLE]
    invoke lstrlenA,eax
    pop ecx
    add eax,ecx
    add eax,3
    cmp eax,320
    jae .done
    invoke lstrcpyA,cnTitleBuffer,dword [esi+4]
    invoke lstrcatA,cnTitleBuffer,cnSeparator
    lea eax,[ebx+MP_TITLE]
    invoke lstrcatA,cnTitleBuffer,eax
    lea eax,[ebx+MP_TITLE]
    invoke lstrcpyA,eax,cnTitleBuffer
.done:
    ret
endp

; Move the exact Chinese-alias matched Modrinth project ID to index 0 (PCL-CE top boost).
proc CnBoostResults uses ebx esi edi,records,count
    cmp [cnMatched],0
    je .done
    cmp [cnMatchedId],0
    je .done
    cmp [count],2
    jb .done
    mov ebx,1
.find:
    cmp ebx,[count]
    jae .done
    imul esi,ebx,MP_SIZE
    add esi,[records]
    invoke lstrcmpA,esi,[cnMatchedId]
    test eax,eax
    jz .promote
    inc ebx
    jmp .find
.promote:
    ; Save matched record into cnSwapBuf
    mov edi,cnSwapBuf
    mov ecx,MP_SIZE/4
    rep movsd
    ; Shift records [0..ebx-1] down by 1 slot
    mov eax,ebx
.shift:
    test eax,eax
    jz .place
    dec eax
    imul esi,eax,MP_SIZE
    add esi,[records]
    lea edi,[esi+MP_SIZE]
    mov ecx,MP_SIZE/4
    rep movsd
    jmp .shift
.place:
    mov esi,cnSwapBuf
    mov edi,[records]
    mov ecx,MP_SIZE/4
    rep movsd
.done:
    ret
endp
