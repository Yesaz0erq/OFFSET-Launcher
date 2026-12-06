; Native streaming ZIP / ZIP64 reader and RFC 1951 Deflate (Inflate) engine.
; Eliminates external tar.exe calls, full-archive 32-bit VA mapping, and
; Windows bsdtar glob/encoding failures while keeping strict path safety.

PZ_REC_NAME = 0         ; dd -> UTF-16 path inside pkZipPool (preceded by dd index at [ptr-4])
PZ_REC_DIR  = 4         ; dd 0=file, 1=directory
PZ_REC_METH = 8         ; dd 0=stored, 8=deflate
PZ_REC_CRC  = 12        ; dd expected CRC-32
PZ_REC_COMP = 16        ; dq compressed size
PZ_REC_SIZE = 24        ; dq uncompressed size
PZ_REC_OFF  = 32        ; dq local file header offset
PZ_REC_FLAG = 40        ; dd general purpose bit flags
PZ_REC_LEN  = 44        ; dd UTF-16 path length in code units
PZ_REC_STRIDE = 48

INF_INBUF_SIZE = 65536
INF_WIN_SIZE   = 32768
INF_WIN_MASK   = 32767

struct INF_STATE
 hFile      dd ?
 outFile    dd ?
 hHash      dd ?
 inBuf      dd ?
 outWin     dd ?
 outMem     dd ?
 inPos      dd ?
 inLen      dd ?
 bitBuf     dd ?
 bitCnt     dd ?
 winPos     dd ?
 winDirty   dd ?
 outUsed    dd ?
 outLimit   dd ?
 crc        dd ?
 compLo     dd ?
 compHi     dd ?
 wroteLo    dd ?
 wroteHi    dd ?
ends

section '.pzipd' data readable writeable
pkZipPool      dd 0
pkZipPoolCap   dd 0
pkZipPoolUsed  dd 0
pkZipTotalHi   dd 0
pkLastZipCount dd 0
pzMacOsx       du '__MACOSX',0
pzDsStore      du '.DS_Store',0
pzOrder        db 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15
pzLenBase      dw 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31
               dw 35,43,51,59,67,83,99,115,131,163,195,227,258
pzLenExtra     db 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2
               db 3,3,3,3,4,4,4,4,5,5,5,5,0
pzDistBase     dw 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193
               dw 257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577
pzDistExtra    db 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6
               db 7,7,8,8,9,9,10,10,11,11,12,12,13,13

; Inflate scratch tables (single worker thread owns pack operations).
infLengths     rb 320
infLitCnt      rw 16
infLitSym      rw 288
infDistCnt     rw 16
infDistSym     rw 32
infCodeCnt     rw 16
infCodeSym     rw 19
pzRawName      rb 2048
pzUniLocal     rb 2048
pzUniCentral   rb 2048
pzLocalHdr     rb 30
pzNormW        rw 1024

section '.pzipc' code readable executable
 nop

proc PzFreeZip
 stdcall FreeMem,[pkZipPool]
 mov [pkZipPool],0
 mov [pkZipPoolCap],0
 mov [pkZipPoolUsed],0
 mov [pkZipCount],0
 mov [pkZipTotal],0
 mov [pkZipTotalHi],0
 ret
endp

; Allocate a UTF-16 string in pkZipPool preceded by a 4-byte record index.
; Returns pointer to the UTF-16 string (4-byte aligned), or 0 on OOM.
proc PzPoolAdd uses ebx esi edi,srcW,lenW,recIdx
 mov eax,[lenW]
 inc eax
 shl eax,1
 add eax,4
 add eax,3
 and eax,not 3
 mov ebx,eax
 mov eax,[pkZipPoolUsed]
 add eax,ebx
 jc .bad
 cmp eax,[pkZipPoolCap]
 jbe .fit
 mov edx,[pkZipPoolCap]
 shl edx,1
 cmp edx,eax
 jae .grow
 mov edx,eax
 add edx,65536
.grow:
 ; Pool pointers are stored directly in pkZipRecords, so pre-size generously
 ; and never relocate after entries exist.
 jmp .bad
.fit:
 mov edi,[pkZipPool]
 add edi,[pkZipPoolUsed]
 mov eax,[recIdx]
 mov [edi],eax
 add edi,4
 mov esi,[srcW]
 mov ecx,[lenW]
 inc ecx
 rep movsw
 mov eax,[pkZipPool]
 add eax,[pkZipPoolUsed]
 add eax,4
 add [pkZipPoolUsed],ebx
 ret
.bad:
 xor eax,eax
 ret
endp

; Parse ZIP extra field buffer for ZIP64 (0001h) and Info-ZIP Unicode Path (7075h).
; Validates 7075h CRC32 against rawName/rawLen when present.
; Returns 1 if valid, 0 if malformed/corrupt 7075h.
; Outputs: [outUniLen] (0 if no 7075h), copies UTF-8 to outUniBuf.
; If pUncomp/pComp/pOff are non-zero, resolves 0xFFFFFFFF ZIP64 values in place.
proc PzParseExtra uses ebx esi edi,extra,extraLen,rawName,rawLen,outUniBuf,outUniLen,pUncomp,pComp,pOff
 local endPtr:DWORD,cur:DWORD
 mov eax,[outUniLen]
 mov dword [eax],0
 mov esi,[extra]
 mov edi,esi
 add edi,[extraLen]
 jc .bad
 mov [endPtr],edi
.loop:
 cmp esi,[endPtr]
 je .good
 lea eax,[esi+4]
 cmp eax,[endPtr]
 ja .bad
 movzx ebx,word [esi+2]
 add eax,ebx
 jc .bad
 cmp eax,[endPtr]
 ja .bad
 mov [cur],eax
 movzx edx,word [esi]
 cmp dx,7075h
 je .unicode
 cmp dx,0001h
 je .zip64
 jmp .next
.unicode:
 cmp ebx,5
 jb .bad
 cmp byte [esi+4],1
 jne .bad
 mov eax,ebx
 sub eax,5
 cmp eax,2047
 ja .bad
 ; Verify CRC32 of raw header filename matches Info-ZIP 7075h field.
 stdcall EzCrcInit
 stdcall EzCrcUpdate,-1,[rawName],[rawLen]
 not eax
 cmp eax,[esi+5]
 jne .bad
 mov ecx,ebx
 sub ecx,5
 mov edx,[outUniLen]
 mov [edx],ecx
 push esi
 push edi
 lea esi,[esi+9]
 mov edi,[outUniBuf]
 rep movsb
 mov byte [edi],0
 pop edi
 pop esi
 jmp .next
.zip64:
 cmp [pUncomp],0
 je .next
 lea edi,[esi+4]
 mov ecx,ebx
 ; Spec order: uncompressed (8), compressed (8), local header offset (8)
 mov eax,[pUncomp]
 cmp dword [eax],0FFFFFFFFh
 jne .z64Comp
 cmp ecx,8
 jb .bad
 mov edx,[edi]
 mov [eax],edx
 mov edx,[edi+4]
 mov [eax+4],edx
 add edi,8
 sub ecx,8
.z64Comp:
 mov eax,[pComp]
 cmp dword [eax],0FFFFFFFFh
 jne .z64Off
 cmp ecx,8
 jb .bad
 mov edx,[edi]
 mov [eax],edx
 mov edx,[edi+4]
 mov [eax+4],edx
 add edi,8
 sub ecx,8
.z64Off:
 mov eax,[pOff]
 cmp dword [eax],0FFFFFFFFh
 jne .next
 cmp ecx,8
 jb .bad
 mov edx,[edi]
 mov [eax],edx
 mov edx,[edi+4]
 mov [eax+4],edx
.next:
 mov esi,[cur]
 jmp .loop
.good:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Normalize and validate a ZIP entry UTF-16 path into pzNormW.
; - Converts '\' to '/'
; - Strips leading './' and redundant '/'
; - Rejects absolute paths, '..', invalid Windows chars, DOS devices
; Returns: 1 = valid normal entry, 2 = ignorable macOS metadata (__MACOSX / .DS_Store), 0 = invalid
; Sets [outIsDir] to 1 if directory entry, 0 if file. [outLen] = UTF-16 code units.
proc PzNormalizePath uses ebx esi edi,srcW,outIsDir,outLen
 local isDir:DWORD,hadSlash:DWORD
 mov [isDir],0
 mov esi,[srcW]
 mov edi,pzNormW
 ; Reject leading '/' or '\' (absolute path).
 mov ax,[esi]
 test ax,ax
 jz .bad
 cmp ax,'/'
 je .bad
 cmp ax,92
 je .bad
 ; Strip any leading './' or '.\' sequences.
.stripDot:
 cmp word [esi],'.'
 jne .copyStart
 mov ax,[esi+2]
 cmp ax,'/'
 je .skipDot
 cmp ax,92
 jne .copyStart
.skipDot:
 add esi,4
 jmp .stripDot
.copyStart:
 ; Copy while converting '\' to '/' and collapsing consecutive '/'.
 mov [hadSlash],0
 xor ecx,ecx
.copy:
 lodsw
 test ax,ax
 jz .copyEnd
 cmp ax,92
 jne .notBack
 mov ax,'/'
.notBack:
 cmp ax,'/'
 jne .storeChar
 cmp [hadSlash],1
 je .copy
 mov [hadSlash],1
 jmp .writeChar
.storeChar:
 mov [hadSlash],0
.writeChar:
 cmp ecx,510
 jae .bad
 stosw
 inc ecx
 jmp .copy
.copyEnd:
 mov word [edi],0
 test ecx,ecx
 jz .skipEntry
 ; Check trailing slash (directory).
 cmp word [edi-2],'/'
 jne .checkComponents
 mov [isDir],1
.checkComponents:
 ; Check if first component is __MACOSX or any component is .DS_Store / ._
 mov esi,pzNormW
 mov edi,esi
 xor ebx,ebx
.scan:
 lodsw
 test ax,ax
 jz .lastComp
 cmp ax,'/'
 je .compEnd
 inc ebx
 jmp .scan
.compEnd:
 ; Skip empty/single-dot components safely; reject '..' via PkComponentSafe.
 cmp ebx,1
 jne .notSingleDot
 cmp word [edi],'.'
 je .bad
.notSingleDot:
 ; Check __MACOSX at root.
 cmp edi,pzNormW
 jne .checkNormComp
 cmp ebx,8
 jne .checkNormComp
 push esi
 mov word [esi-2],0
 invoke lstrcmpiW,edi,pzMacOsx
 mov word [esi-2],'/'
 pop esi
 test eax,eax
 jz .skipEntry
.checkNormComp:
 stdcall PkComponentSafe,edi,ebx
 test eax,eax
 jz .bad
 mov edi,esi
 xor ebx,ebx
 jmp .scan
.lastComp:
 test ebx,ebx
 jz .doneDir
 ; Check .DS_Store
 invoke lstrcmpiW,edi,pzDsStore
 test eax,eax
 jz .skipEntry
 ; Check AppleDouble '._' prefix
 cmp word [edi],'.'
 jne .checkLastSafe
 cmp word [edi+2],'_'
 je .skipEntry
.checkLastSafe:
 stdcall PkComponentSafe,edi,ebx
 test eax,eax
 jz .bad
 jmp .doneOk
.doneDir:
 cmp [isDir],1
 jne .bad
 ; Check if root dir entry is '__MACOSX/'
 invoke lstrlenW,pzNormW
 cmp eax,9
 jne .doneOk
 mov word [pzNormW+16],0
 invoke lstrcmpiW,pzNormW,pzMacOsx
 mov word [pzNormW+16],'/'
 test eax,eax
 jz .skipEntry
.doneOk:
 mov eax,[outIsDir]
 mov edx,[isDir]
 mov [eax],edx
 invoke lstrlenW,pzNormW
 mov edx,[outLen]
 mov [edx],eax
 mov eax,1
 ret
.skipEntry:
 mov eax,2
 ret
.bad:
 xor eax,eax
 ret
endp

; Decode raw ZIP filename into pkWide using 7075h UTF-8, GP bit 11 UTF-8,
; or UTF-8 -> CP_ACP -> GBK (936) fallback for Windows/Chinese archives.
proc PzDecodeName,rawName,rawLen,uniName,uniLen,flags
 cmp [uniLen],0
 je .noUni
 invoke MultiByteToWideChar,65001,8,[uniName],-1,pkWide,512
 test eax,eax
 jnz .ok
 xor eax,eax
 ret
.noUni:
 test [flags],800h
 jz .tryUtf8
 invoke MultiByteToWideChar,65001,8,[rawName],-1,pkWide,512
 test eax,eax
 jnz .ok
 xor eax,eax
 ret
.tryUtf8:
 invoke MultiByteToWideChar,65001,8,[rawName],-1,pkWide,512
 test eax,eax
 jnz .ok
 ; Non-UTF-8 archive from Windows Explorer / WinRAR / Bandizip: try ACP then GBK.
 invoke MultiByteToWideChar,0,0,[rawName],-1,pkWide,512
 test eax,eax
 jnz .ok
 invoke MultiByteToWideChar,936,0,[rawName],-1,pkWide,512
 test eax,eax
 jnz .ok
 xor eax,eax
 ret
.ok:
 mov eax,1
 ret
endp

; Streaming ZIP / ZIP64 Central Directory parser.
; Opens [path], validates EOCD + Central Directory + local headers, populates
; pkZipRecords / pkZipNames, and runs PkDetectArchive.
proc PkReadZip uses ebx esi edi,path
 locals
  hFile       dd ?
  fileSizeLo  dd ?
  fileSizeHi  dd ?
  tailBuf     dd ?
  tailSize    dd ?
  tailOffLo   dd ?
  tailOffHi   dd ?
  eocdPtr     dd ?
  cdBuf       dd ?
  cdSizeLo    dd ?
  cdSizeHi    dd ?
  cdOffLo     dd ?
  cdOffHi     dd ?
  totalEntLo  dd ?
  totalEntHi  dd ?
  cur         dd ?
  cdEnd       dd ?
  got         dd ?
  idx         dd ?
  flags       dd ?
  method      dd ?
  crc         dd ?
  compLo      dd ?
  compHi      dd ?
  uncompLo    dd ?
  uncompHi    dd ?
  locOffLo    dd ?
  locOffHi    dd ?
  nameLen     dd ?
  extraLen    dd ?
  commLen     dd ?
  uniCLen     dd ?
  uniLLen     dd ?
  isDir       dd ?
  normLen     dd ?
  locExtraBuf dd ?
  z64LocOffLo dd ?
  z64LocOffHi dd ?
  z64Buf      rb 56
  result      dd ?
 endl
 mov [pkLastZipCount],0
 stdcall PzFreeZip
 mov [hFile],-1
 mov [tailBuf],0
 mov [cdBuf],0
 mov [locExtraBuf],0
 mov [result],0
 mov [pkManifest],0
 invoke CreateFileW,[path],GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .done
 mov [hFile],eax
 invoke GetFileSizeEx,eax,addr fileSizeLo
 test eax,eax
 jz .done
 ; Must be at least 22 bytes.
 cmp [fileSizeHi],0
 jne .sizeOk
 cmp [fileSizeLo],22
 jb .done
.sizeOk:
 mov eax,[fileSizeLo]
 mov [pkZipBytes],eax
 ; Read tail (up to 65557 bytes) to locate EOCD.
 mov [tailSize],65557
 cmp [fileSizeHi],0
 jne .tailSeek
 cmp [fileSizeLo],65557
 jae .tailSeek
 mov eax,[fileSizeLo]
 mov [tailSize],eax
.tailSeek:
 mov eax,[fileSizeLo]
 mov edx,[fileSizeHi]
 sub eax,[tailSize]
 sbb edx,0
 mov [tailOffLo],eax
 mov [tailOffHi],edx
 invoke GetProcessHeap
 invoke HeapAlloc,eax,0,[tailSize]
 test eax,eax
 jz .done
 mov [tailBuf],eax
 invoke SetFilePointerEx,[hFile],[tailOffLo],[tailOffHi],0,FILE_BEGIN
 test eax,eax
 jz .done
 invoke ReadFile,[hFile],[tailBuf],[tailSize],addr got,0
 test eax,eax
 jz .done
 mov eax,[got]
 cmp eax,[tailSize]
 jne .done
 ; Scan backwards for EOCD (06054B50h) matching exact comment length.
 mov esi,[tailBuf]
 add esi,[tailSize]
 sub esi,22
.findEocd:
 cmp dword [esi],06054B50h
 jne .prevEocd
 movzx eax,word [esi+20]
 lea ecx,[esi+22+eax]
 mov edx,[tailBuf]
 add edx,[tailSize]
 cmp ecx,edx
 je .eocdFound
.prevEocd:
 cmp esi,[tailBuf]
 jbe .done
 dec esi
 jmp .findEocd
.eocdFound:
 mov [eocdPtr],esi
 ; Multi-disk archives unsupported unless ZIP64 overrides 0xFFFF.
 movzx eax,word [esi+4]
 movzx edx,word [esi+6]
 cmp ax,0FFFFh
 je .checkZ64
 test eax,eax
 jnz .done
 test edx,edx
 jnz .done
.checkZ64:
 movzx eax,word [esi+10]
 mov [totalEntLo],eax
 mov [totalEntHi],0
 mov eax,[esi+12]
 mov [cdSizeLo],eax
 mov [cdSizeHi],0
 mov eax,[esi+16]
 mov [cdOffLo],eax
 mov [cdOffHi],0
 ; Check ZIP64 EOCD Locator (20 bytes before EOCD).
 mov eax,esi
 sub eax,[tailBuf]
 cmp eax,20
 jb .eocdReady
 cmp dword [esi-20],07064B50h
 jne .eocdReady
 mov eax,[esi-12]
 mov [z64LocOffLo],eax
 mov eax,[esi-8]
 mov [z64LocOffHi],eax
 invoke SetFilePointerEx,[hFile],[z64LocOffLo],[z64LocOffHi],0,FILE_BEGIN
 test eax,eax
 jz .done
 invoke ReadFile,[hFile],addr z64Buf,56,addr got,0
 test eax,eax
 jz .done
 cmp [got],56
 jne .done
 cmp dword [z64Buf],06064B50h
 jne .done
 ; Check disk numbers == 0 in ZIP64 EOCD.
 cmp dword [z64Buf+16],0
 jne .done
 cmp dword [z64Buf+20],0
 jne .done
 mov eax,dword [z64Buf+32]
 mov [totalEntLo],eax
 mov eax,dword [z64Buf+36]
 mov [totalEntHi],eax
 mov eax,dword [z64Buf+40]
 mov [cdSizeLo],eax
 mov eax,dword [z64Buf+44]
 mov [cdSizeHi],eax
 mov eax,dword [z64Buf+48]
 mov [cdOffLo],eax
 mov eax,dword [z64Buf+52]
 mov [cdOffHi],eax
.eocdReady:
 cmp [totalEntHi],0
 jne .done
 cmp [totalEntLo],0
 je .done
 cmp [totalEntLo],PK_ZMAX
 ja .done
 cmp [cdSizeHi],0
 jne .done
 cmp [cdSizeLo],46
 jb .done
 cmp [cdSizeLo],67108864        ; 64 MiB central directory sanity cap
 ja .done
 ; Verify cdOff + cdSize <= fileSize.
 mov eax,[cdOffLo]
 mov edx,[cdOffHi]
 add eax,[cdSizeLo]
 adc edx,0
 jc .done
 cmp edx,[fileSizeHi]
 ja .done
 jb .cdAlloc
 cmp eax,[fileSizeLo]
 ja .done
.cdAlloc:
 invoke GetProcessHeap
 invoke HeapAlloc,eax,0,[cdSizeLo]
 test eax,eax
 jz .done
 mov [cdBuf],eax
 invoke SetFilePointerEx,[hFile],[cdOffLo],[cdOffHi],0,FILE_BEGIN
 test eax,eax
 jz .done
 invoke ReadFile,[hFile],[cdBuf],[cdSizeLo],addr got,0
 test eax,eax
 jz .done
 mov eax,[got]
 cmp eax,[cdSizeLo]
 jne .done
 ; Pre-allocate UTF-16 name pool: cdSize*2 + totalEnt*12 + 65536 (never reallocates).
 mov eax,[cdSizeLo]
 shl eax,1
 jc .done
 mov edx,[totalEntLo]
 imul edx,16
 add eax,edx
 jc .done
 add eax,65536
 jc .done
 mov [pkZipPoolCap],eax
 invoke GetProcessHeap
 invoke HeapAlloc,eax,0,[pkZipPoolCap]
 test eax,eax
 jz .done
 mov [pkZipPool],eax
 mov [pkZipPoolUsed],0
 ; Allocate scratch buffer for local extra field validation (65536 bytes).
 invoke GetProcessHeap
 invoke HeapAlloc,eax,0,65536
 test eax,eax
 jz .done
 mov [locExtraBuf],eax

 mov eax,[cdBuf]
 mov [cur],eax
 add eax,[cdSizeLo]
 mov [cdEnd],eax
 mov [idx],0
.entryLoop:
 mov eax,[idx]
 cmp eax,[totalEntLo]
 jae .allParsed
 mov esi,[cur]
 lea eax,[esi+46]
 cmp eax,[cdEnd]
 ja .done
 cmp dword [esi],02014B50h
 jne .done
 ; Flags: reject encrypted (bit 0) and strong encryption (bit 6).
 movzx eax,word [esi+8]
 mov [flags],eax
 test eax,41h
 jnz .done
 ; Method: only Stored (0) and Deflate (8).
 movzx eax,word [esi+10]
 mov [method],eax
 test eax,eax
 jz .methodOk
 cmp eax,8
 jne .done
.methodOk:
 mov eax,[esi+16]
 mov [crc],eax
 mov eax,[esi+20]
 mov [compLo],eax
 mov [compHi],0
 mov eax,[esi+24]
 mov [uncompLo],eax
 mov [uncompHi],0
 mov eax,[esi+42]
 mov [locOffLo],eax
 mov [locOffHi],0
 movzx eax,word [esi+28]
 test eax,eax
 jz .done
 cmp eax,2047
 ja .done
 mov [nameLen],eax
 movzx eax,word [esi+30]
 mov [extraLen],eax
 movzx eax,word [esi+32]
 mov [commLen],eax
 ; Advance cur and check bounds.
 mov eax,[nameLen]
 add eax,[extraLen]
 add eax,[commLen]
 add eax,46
 add eax,esi
 jc .done
 cmp eax,[cdEnd]
 ja .done
 mov [cur],eax
 ; Reject symlinks (Unix S_IFLNK) and Windows reparse points.
 movzx edx,byte [esi+5]         ; version made by OS
 mov eax,[esi+38]               ; external attributes
 cmp dl,3                       ; Unix
 je .checkUnixAttr
 cmp dl,19                      ; macOS
 je .checkUnixAttr
 test eax,400h                  ; Windows FILE_ATTRIBUTE_REPARSE_POINT
 jnz .done
 jmp .attrOk
.checkUnixAttr:
 shr eax,16
 and eax,0F000h
 cmp eax,0A000h                 ; S_IFLNK
 je .done
.attrOk:
 ; Copy raw filename and reject embedded NULs.
 push esi
 add esi,46
 mov edi,pzRawName
 mov ecx,[nameLen]
.copyRaw:
 lodsb
 test al,al
 jz .rawBad
 stosb
 dec ecx
 jnz .copyRaw
 mov byte [edi],0
 pop esi
 jmp .rawOk
.rawBad:
 pop esi
 jmp .done
.rawOk:
 ; Parse central extra fields (ZIP64 + 7075h).
 lea eax,[esi+46]
 add eax,[nameLen]
 stdcall PzParseExtra,eax,[extraLen],pzRawName,[nameLen],pzUniCentral,addr uniCLen,addr uncompLo,addr compLo,addr locOffLo
 test eax,eax
 jz .done
 ; Stored entries must have compSize == uncompSize.
 cmp [method],0
 jne .sizeCheck
 mov eax,[compLo]
 cmp eax,[uncompLo]
 jne .done
 mov eax,[compHi]
 cmp eax,[uncompHi]
 jne .done
.sizeCheck:
 ; Reject absurd single-entry sizes > 2 GiB (Windows 32-bit compatibility).
 cmp [uncompHi],0
 jne .done
 cmp [uncompLo],2147483647
 ja .done
 ; Check local header at locOffLo:locOffHi (signature, method, nameLen, 7075h).
 invoke SetFilePointerEx,[hFile],[locOffLo],[locOffHi],0,FILE_BEGIN
 test eax,eax
 jz .done
 invoke ReadFile,[hFile],pzLocalHdr,30,addr got,0
 test eax,eax
 jz .done
 cmp [got],30
 jne .done
 cmp dword [pzLocalHdr],04034B50h
 jne .done
 movzx eax,word [pzLocalHdr+8]
 cmp eax,[method]
 jne .done
 movzx eax,word [pzLocalHdr+26]
 cmp eax,[nameLen]
 jne .done
 movzx ebx,word [pzLocalHdr+28] ; local extra length
 mov [uniLLen],0
 test ebx,ebx
 jz .localChecked
 ; Skip local filename, read local extra and validate 7075h if present.
 invoke SetFilePointerEx,[hFile],[nameLen],0,0,FILE_CURRENT
 test eax,eax
 jz .done
 invoke ReadFile,[hFile],[locExtraBuf],ebx,addr got,0
 test eax,eax
 jz .done
 cmp [got],ebx
 jne .done
 stdcall PzParseExtra,[locExtraBuf],ebx,pzRawName,[nameLen],pzUniLocal,addr uniLLen,0,0,0
 test eax,eax
 jz .done
 ; If both local and central carry 7075h, they must agree (security check).
 cmp [uniLLen],0
 je .localChecked
 cmp [uniCLen],0
 je .useLocalUni
 mov eax,[uniLLen]
 cmp eax,[uniCLen]
 jne .done
 mov esi,pzUniLocal
 mov edi,pzUniCentral
 mov ecx,eax
 repe cmpsb
 jne .done
 jmp .localChecked
.useLocalUni:
 mov ecx,[uniLLen]
 mov [uniCLen],ecx
 mov esi,pzUniLocal
 mov edi,pzUniCentral
 inc ecx
 rep movsb
.localChecked:
 ; Decode filename to UTF-16 in pkWide.
 stdcall PzDecodeName,pzRawName,[nameLen],pzUniCentral,[uniCLen],[flags]
 test eax,eax
 jz .done
 ; Normalize and validate path.
 stdcall PzNormalizePath,pkWide,addr isDir,addr normLen
 test eax,eax
 jz .done
 cmp eax,2
 je .nextEntry                  ; ignorable __MACOSX / .DS_Store
 ; Directories must have 0 uncompressed size.
 cmp [isDir],1
 jne .notDirCheck
 cmp [uncompLo],0
 jne .done
.notDirCheck:
 ; Check for duplicate entry name (case-insensitive).
 stdcall PkNameIndex,pkZipNames,[pkZipCount],pzNormW,0
 test eax,eax
 jz .insertNew
 ; Duplicate entry: update in-place if same file/dir kind (later entry wins, like QuaZip).
 mov ebx,[eax-4]
 imul edi,ebx,PZ_REC_STRIDE
 add edi,pkZipRecords
 mov eax,[isDir]
 cmp eax,[edi+PZ_REC_DIR]
 jne .done                      ; file/dir collision -> reject
 ; Subtract old size, add new size.
 mov eax,[edi+PZ_REC_SIZE]
 sub [pkZipTotal],eax
 sbb [pkZipTotalHi],0
 jmp .fillRecord
.insertNew:
 mov ebx,[pkZipCount]
 cmp ebx,PK_ZMAX
 jae .done
 stdcall PzPoolAdd,pzNormW,[normLen],ebx
 test eax,eax
 jz .done
 mov edi,eax
 stdcall PkNameIndex,pkZipNames,[pkZipCount],edi,1
 test eax,eax
 jnz .done
 imul eax,ebx,PZ_REC_STRIDE
 add eax,pkZipRecords
 mov [eax+PZ_REC_NAME],edi
 mov edi,eax
 inc [pkZipCount]
.fillRecord:
 mov eax,[isDir]
 mov [edi+PZ_REC_DIR],eax
 mov eax,[method]
 mov [edi+PZ_REC_METH],eax
 mov eax,[crc]
 mov [edi+PZ_REC_CRC],eax
 mov eax,[compLo]
 mov [edi+PZ_REC_COMP],eax
 mov eax,[compHi]
 mov [edi+PZ_REC_COMP+4],eax
 mov eax,[uncompLo]
 mov [edi+PZ_REC_SIZE],eax
 mov eax,[uncompHi]
 mov [edi+PZ_REC_SIZE+4],eax
 mov eax,[locOffLo]
 mov [edi+PZ_REC_OFF],eax
 mov eax,[locOffHi]
 mov [edi+PZ_REC_OFF+4],eax
 mov eax,[flags]
 mov [edi+PZ_REC_FLAG],eax
 mov eax,[normLen]
 mov [edi+PZ_REC_LEN],eax
 ; Accumulate total uncompressed size (64-bit).
 mov eax,[uncompLo]
 add [pkZipTotal],eax
 adc [pkZipTotalHi],0
.nextEntry:
 inc [idx]
 jmp .entryLoop
.allParsed:
 mov eax,[pkZipCount]
 mov [pkLastZipCount],eax
 cmp [pkZipCount],0
 je .done
 stdcall PkDetectArchive
 mov [result],eax
.done:
 stdcall FreeMem,[locExtraBuf]
 stdcall FreeMem,[cdBuf]
 stdcall FreeMem,[tailBuf]
 cmp [hFile],-1
 je .return
 invoke CloseHandle,[hFile]
.return:
 cmp [result],0
 jne .ok
 stdcall PzFreeZip
.ok:
 mov eax,[result]
 ret
endp

; ============================================================================
; Native RFC 1951 Inflate + Stored ZIP Entry Streamer
; ============================================================================

; Flush dirty bytes in outWin[0..winPos-1] (or [winDirty..winPos-1]) to output.
proc InfFlush uses ebx esi edi,st
 local got:DWORD,want:DWORD
 mov ebx,[st]
 mov eax,[ebx+INF_STATE.winPos]
 mov edx,[ebx+INF_STATE.winDirty]
 sub eax,edx
 jz .ok
 mov [want],eax
 mov ecx,eax
 mov esi,[ebx+INF_STATE.outWin]
 add esi,edx
 ; Update CRC-32 and written count.
 stdcall EzCrcUpdate,[ebx+INF_STATE.crc],esi,[want]
 mov [ebx+INF_STATE.crc],eax
 mov ecx,[want]
 add [ebx+INF_STATE.wroteLo],ecx
 adc [ebx+INF_STATE.wroteHi],0
 mov eax,[ebx+INF_STATE.winPos]
 mov [ebx+INF_STATE.winDirty],eax
 ; Check cancellation.
 cmp [engineCancel],0
 jne .bad
 cmp [modCancel],0
 jne .bad
 cmp [ebx+INF_STATE.hHash],0
 je .notHash
 invoke CryptHashData,[ebx+INF_STATE.hHash],esi,[want],0
 test eax,eax
 jz .bad
 mov eax,1
 ret
.notHash:
 cmp [ebx+INF_STATE.outFile],-1
 je .toMem
 invoke WriteFile,[ebx+INF_STATE.outFile],esi,[want],addr got,0
 test eax,eax
 jz .bad
 mov eax,[got]
 cmp eax,[want]
 jne .bad
 mov eax,1
 ret
.toMem:
 mov ecx,[want]
 mov eax,[ebx+INF_STATE.outUsed]
 add eax,ecx
 jc .bad
 cmp eax,[ebx+INF_STATE.outLimit]
 ja .bad
 mov edi,[ebx+INF_STATE.outMem]
 add edi,[ebx+INF_STATE.outUsed]
 mov [ebx+INF_STATE.outUsed],eax
 rep movsb
 mov eax,1
 ret
.ok:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Refill inBuf from hFile (respecting compLo:compHi). Returns 1 if >=1 byte read, 0 on EOF/err.
proc InfRefill uses ebx,st
 local want:DWORD,got:DWORD
 mov ebx,[st]
 mov eax,[ebx+INF_STATE.compLo]
 or eax,[ebx+INF_STATE.compHi]
 jz .eof
 mov eax,INF_INBUF_SIZE
 cmp [ebx+INF_STATE.compHi],0
 jne .read
 cmp [ebx+INF_STATE.compLo],eax
 jae .read
 mov eax,[ebx+INF_STATE.compLo]
.read:
 mov [want],eax
 invoke ReadFile,[ebx+INF_STATE.hFile],[ebx+INF_STATE.inBuf],eax,addr got,0
 test eax,eax
 jz .eof
 mov eax,[got]
 test eax,eax
 jz .eof
 mov [ebx+INF_STATE.inPos],0
 mov [ebx+INF_STATE.inLen],eax
 sub [ebx+INF_STATE.compLo],eax
 sbb [ebx+INF_STATE.compHi],0
 mov eax,1
 ret
.eof:
 xor eax,eax
 ret
endp

; Read next byte into AL. Returns 1 on success (byte in EDX), 0 on EOF/error.
proc InfNextByte uses ebx,st
 mov ebx,[st]
 mov eax,[ebx+INF_STATE.inPos]
 cmp eax,[ebx+INF_STATE.inLen]
 jb .have
 stdcall InfRefill,ebx
 test eax,eax
 jz .bad
 xor eax,eax
.have:
 mov edx,[ebx+INF_STATE.inBuf]
 movzx edx,byte [edx+eax]
 inc eax
 mov [ebx+INF_STATE.inPos],eax
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Read `need` bits (0..16) into EAX. Sets ECX=1 on success, ECX=0 on EOF.
proc InfBits uses ebx,st,need
 mov ebx,[st]
 mov ecx,[need]
 test ecx,ecx
 jz .zero
.fill:
 cmp [ebx+INF_STATE.bitCnt],ecx
 jae .take
 push ecx
 stdcall InfNextByte,ebx
 pop ecx
 test eax,eax
 jz .bad
 push ecx
 mov ecx,[ebx+INF_STATE.bitCnt]
 shl edx,cl
 or [ebx+INF_STATE.bitBuf],edx
 add [ebx+INF_STATE.bitCnt],8
 pop ecx
 jmp .fill
.take:
 mov eax,1
 shl eax,cl
 dec eax
 and eax,[ebx+INF_STATE.bitBuf]
 shr [ebx+INF_STATE.bitBuf],cl
 sub [ebx+INF_STATE.bitCnt],ecx
 mov ecx,1
 ret
.zero:
 xor eax,eax
 mov ecx,1
 ret
.bad:
 xor eax,eax
 xor ecx,ecx
 ret
endp

; Build canonical Huffman table from lengths[0..numSyms-1].
; Returns 1 on valid tree, 0 on over-subscribed tree.
proc InfBuild uses ebx esi edi,lengths,numSyms,cntTbl,symTbl
 local offs[16]:WORD
 mov edi,[cntTbl]
 xor eax,eax
 mov ecx,8
 rep stosd
 mov esi,[lengths]
 mov ecx,[numSyms]
 mov edi,[cntTbl]
.countLoop:
 movzx eax,byte [esi]
 cmp eax,15
 ja .bad
 inc word [edi+eax*2]
 inc esi
 dec ecx
 jnz .countLoop
 ; Check over-subscription (allow empty tree when all lengths are 0).
 mov word [edi],0
 mov ebx,1                      ; left = 1
 mov ecx,1
.checkLoop:
 shl ebx,1
 movzx eax,word [edi+ecx*2]
 sub ebx,eax
 js .bad
 inc ecx
 cmp ecx,15
 jbe .checkLoop
 ; Compute offsets per length.
 mov word [offs+2],0
 mov ecx,1
.offsLoop:
 movzx eax,word [offs+ecx*2]
 movzx edx,word [edi+ecx*2]
 add eax,edx
 mov [offs+ecx*2+2],ax
 inc ecx
 cmp ecx,15
 jb .offsLoop
 ; Fill symbol table.
 mov esi,[lengths]
 mov edi,[symTbl]
 xor ebx,ebx
.fillSym:
 cmp ebx,[numSyms]
 jae .good
 movzx eax,byte [esi+ebx]
 test eax,eax
 jz .nextSym
 movzx edx,word [offs+eax*2]
 mov [edi+edx*2],bx
 inc word [offs+eax*2]
.nextSym:
 inc ebx
 jmp .fillSym
.good:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Decode one Huffman symbol. Returns symbol in EAX, or -1 on error.
proc InfDecode uses ebx esi edi,pState,cntTbl,symTbl
 locals
  hCode  dd ?
  hFirst dd ?
  hIndex dd ?
  hLen   dd ?
 endl
 mov ebx,[pState]
 mov [hCode],0
 mov [hFirst],0
 mov [hIndex],0
 mov [hLen],1
 mov esi,[cntTbl]
.loop:
 ; Pull 1 bit.
 cmp [ebx+INF_STATE.bitCnt],0
 jne .haveBit
 stdcall InfNextByte,ebx
 test eax,eax
 jz .bad
 mov [ebx+INF_STATE.bitBuf],edx
 mov [ebx+INF_STATE.bitCnt],8
.haveBit:
 mov eax,[ebx+INF_STATE.bitBuf]
 mov edx,eax
 and edx,1
 shr eax,1
 mov [ebx+INF_STATE.bitBuf],eax
 dec [ebx+INF_STATE.bitCnt]
 mov eax,[hCode]
 shl eax,1
 or eax,edx
 mov [hCode],eax
 mov edi,[hLen]
 movzx ecx,word [esi+edi*2]
 mov edx,eax
 sub edx,[hFirst]
 cmp edx,ecx
 jl .found
 add [hIndex],ecx
 mov eax,[hFirst]
 add eax,ecx
 shl eax,1
 mov [hFirst],eax
 inc edi
 mov [hLen],edi
 cmp edi,15
 jbe .loop
.bad:
 or eax,-1
 ret
.found:
 add edx,[hIndex]
 mov edi,[symTbl]
 movzx eax,word [edi+edx*2]
 ret
endp

; Emit one byte in AL to outWin, flushing when window fills.
proc InfPutByte uses ebx,st,val
 mov ebx,[st]
 mov edx,[ebx+INF_STATE.winPos]
 mov eax,[ebx+INF_STATE.outWin]
 mov cl,byte [val]
 mov [eax+edx],cl
 inc edx
 mov [ebx+INF_STATE.winPos],edx
 cmp edx,INF_WIN_SIZE
 jb .ok
 stdcall InfFlush,ebx
 test eax,eax
 jz .bad
 mov [ebx+INF_STATE.winPos],0
 mov [ebx+INF_STATE.winDirty],0
.ok:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Decode compressed literal/length/distance stream using current infLit* and infDist* tables.
proc InfCodes uses ebx esi edi,st
 locals
  sym  dd ?
  len  dd ?
  dist dd ?
 endl
 mov ebx,[st]
.loop:
 stdcall InfDecode,ebx,infLitCnt,infLitSym
 cmp eax,-1
 je .bad
 cmp eax,256
 je .endBlock
 ja .match
 ; Literal byte.
 stdcall InfPutByte,ebx,eax
 test eax,eax
 jz .bad
 jmp .loop
.match:
 sub eax,257
 cmp eax,28
 ja .bad
 mov [sym],eax
 movzx esi,word [pzLenBase+eax*2]
 movzx ecx,byte [pzLenExtra+eax]
 stdcall InfBits,ebx,ecx
 test ecx,ecx
 jz .bad
 add esi,eax
 mov [len],esi
 ; Distance symbol.
 stdcall InfDecode,ebx,infDistCnt,infDistSym
 cmp eax,-1
 je .bad
 cmp eax,29
 ja .bad
 movzx esi,word [pzDistBase+eax*2]
 movzx ecx,byte [pzDistExtra+eax]
 stdcall InfBits,ebx,ecx
 test ecx,ecx
 jz .bad
 add esi,eax
 mov [dist],esi
 ; Copy [len] bytes from (winPos - dist) & INF_WIN_MASK.
 mov esi,[ebx+INF_STATE.outWin]
 mov edi,[ebx+INF_STATE.winPos]
 mov ecx,[len]
.copy:
 mov edx,edi
 sub edx,[dist]
 and edx,INF_WIN_MASK
 mov al,[esi+edx]
 mov [esi+edi],al
 inc edi
 cmp edi,INF_WIN_SIZE
 jb .nextCopy
 mov [ebx+INF_STATE.winPos],edi
 push ecx
 stdcall InfFlush,ebx
 pop ecx
 test eax,eax
 jz .bad
 xor edi,edi
 mov [ebx+INF_STATE.winPos],0
 mov [ebx+INF_STATE.winDirty],0
.nextCopy:
 dec ecx
 jnz .copy
 mov [ebx+INF_STATE.winPos],edi
 jmp .loop
.endBlock:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Inflate a complete RFC 1951 stream from INF_STATE. Returns 1 on success.
proc InfRun uses ebx esi edi,st
 locals
  bfinal dd ?
  btype  dd ?
  nlit   dd ?
  ndist  dd ?
  ncode  dd ?
  i      dd ?
  repCnt dd ?
  repVal dd ?
  rawLen dd ?
  nLen   dd ?
 endl
 mov ebx,[st]
.block:
 stdcall InfBits,ebx,1
 test ecx,ecx
 jz .bad
 mov [bfinal],eax
 stdcall InfBits,ebx,2
 test ecx,ecx
 jz .bad
 mov [btype],eax
 cmp eax,0
 je .stored
 cmp eax,1
 je .fixed
 cmp eax,2
 je .dynamic
 jmp .bad
.stored:
 ; Discard partial bits to byte boundary.
 mov [ebx+INF_STATE.bitBuf],0
 mov [ebx+INF_STATE.bitCnt],0
 stdcall InfNextByte,ebx
 test eax,eax
 jz .bad
 mov esi,edx
 stdcall InfNextByte,ebx
 test eax,eax
 jz .bad
 shl edx,8
 or esi,edx
 mov [rawLen],esi
 stdcall InfNextByte,ebx
 test eax,eax
 jz .bad
 mov esi,edx
 stdcall InfNextByte,ebx
 test eax,eax
 jz .bad
 shl edx,8
 or esi,edx
 mov eax,[rawLen]
 not eax
 and eax,0FFFFh
 cmp eax,esi
 jne .bad
 mov ecx,[rawLen]
 test ecx,ecx
 jz .blockDone
.storedLoop:
 push ecx
 stdcall InfNextByte,ebx
 pop ecx
 test eax,eax
 jz .bad
 push ecx
 stdcall InfPutByte,ebx,edx
 pop ecx
 test eax,eax
 jz .bad
 dec ecx
 jnz .storedLoop
 jmp .blockDone
.fixed:
 mov edi,infLengths
 mov al,8
 mov ecx,144
 rep stosb
 mov al,9
 mov ecx,112
 rep stosb
 mov al,7
 mov ecx,24
 rep stosb
 mov al,8
 mov ecx,8
 rep stosb
 stdcall InfBuild,infLengths,288,infLitCnt,infLitSym
 test eax,eax
 jz .bad
 mov edi,infLengths
 mov al,5
 mov ecx,32
 rep stosb
 stdcall InfBuild,infLengths,32,infDistCnt,infDistSym
 test eax,eax
 jz .bad
 stdcall InfCodes,ebx
 test eax,eax
 jz .bad
 jmp .blockDone
.dynamic:
 stdcall InfBits,ebx,5
 test ecx,ecx
 jz .bad
 add eax,257
 cmp eax,286
 ja .bad
 mov [nlit],eax
 stdcall InfBits,ebx,5
 test ecx,ecx
 jz .bad
 add eax,1
 cmp eax,30
 ja .bad
 mov [ndist],eax
 stdcall InfBits,ebx,4
 test ecx,ecx
 jz .bad
 add eax,4
 mov [ncode],eax
 mov edi,infLengths
 xor eax,eax
 mov ecx,5
 rep stosd
 mov [i],0
.codeLenLoop:
 mov eax,[i]
 cmp eax,[ncode]
 jae .buildCodeLen
 stdcall InfBits,ebx,3
 test ecx,ecx
 jz .bad
 mov edx,[i]
 movzx edx,byte [pzOrder+edx]
 mov [infLengths+edx],al
 inc [i]
 jmp .codeLenLoop
.buildCodeLen:
 stdcall InfBuild,infLengths,19,infCodeCnt,infCodeSym
 test eax,eax
 jz .bad
 mov esi,[nlit]
 add esi,[ndist]
 mov [i],0
.symLenLoop:
 mov eax,[i]
 cmp eax,esi
 jae .buildDynamic
 stdcall InfDecode,ebx,infCodeCnt,infCodeSym
 cmp eax,-1
 je .bad
 cmp eax,16
 jb .symLit
 je .sym16
 cmp eax,17
 je .sym17
 ; 18: repeat 0 for 11..138 times.
 stdcall InfBits,ebx,7
 test ecx,ecx
 jz .bad
 add eax,11
 mov [repCnt],eax
 mov [repVal],0
 jmp .symRep
.sym17:
 stdcall InfBits,ebx,3
 test ecx,ecx
 jz .bad
 add eax,3
 mov [repCnt],eax
 mov [repVal],0
 jmp .symRep
.sym16:
 cmp [i],0
 je .bad
 stdcall InfBits,ebx,2
 test ecx,ecx
 jz .bad
 add eax,3
 mov [repCnt],eax
 mov edx,[i]
 movzx eax,byte [infLengths+edx-1]
 mov [repVal],eax
.symRep:
 mov eax,[i]
 add eax,[repCnt]
 cmp eax,esi
 ja .bad
 mov edi,infLengths
 add edi,[i]
 mov ecx,[repCnt]
 mov eax,[repVal]
 rep stosb
 mov eax,[repCnt]
 add [i],eax
 jmp .symLenLoop
.symLit:
 mov edx,[i]
 mov [infLengths+edx],al
 inc [i]
 jmp .symLenLoop
.buildDynamic:
 ; End-of-block symbol (256) must have non-zero length.
 cmp byte [infLengths+256],0
 je .bad
 stdcall InfBuild,infLengths,[nlit],infLitCnt,infLitSym
 test eax,eax
 jz .bad
 mov eax,infLengths
 add eax,[nlit]
 stdcall InfBuild,eax,[ndist],infDistCnt,infDistSym
 test eax,eax
 jz .bad
 stdcall InfCodes,ebx
 test eax,eax
 jz .bad
.blockDone:
 cmp [bfinal],0
 je .block
 stdcall InfFlush,ebx
 ret
.bad:
 xor eax,eax
 ret
endp

; Stream one indexed ZIP entry either to a file (destPathW != 0) or memory
; (outMem != 0, outLimit = max bytes). Verifies exact size and CRC-32.
proc PzExtractEntry uses ebx esi edi,index,destPathW,outMem,outLimit
 locals
  st       INF_STATE
  hZip     dd ?
  hOut     dd ?
  inBuf    dd ?
  outWin   dd ?
  rec      dd ?
  got      dd ?
  written  dd ?
  dataLo   dd ?
  dataHi   dd ?
  remLo    dd ?
  remHi    dd ?
  chunk    dd ?
  result   dd ?
 endl
 mov [hZip],-1
 mov [hOut],-1
 mov [inBuf],0
 mov [outWin],0
 mov [result],0
 mov eax,[index]
 cmp eax,[pkZipCount]
 jae .done
 imul ebx,eax,PZ_REC_STRIDE
 add ebx,pkZipRecords
 mov [rec],ebx
 cmp dword [ebx+PZ_REC_DIR],0
 jne .done
 ; Check memory destination limit upfront.
 cmp [destPathW],0
 jne .openZip
 cmp dword [ebx+PZ_REC_SIZE+4],0
 jne .done
 mov eax,[ebx+PZ_REC_SIZE]
 cmp eax,[outLimit]
 ja .done
.openZip:
 invoke CreateFileW,pkArchive,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .done
 mov [hZip],eax
 ; Seek to local header to determine exact data start (30 + localNameLen + localExtraLen).
 invoke SetFilePointerEx,[hZip],dword [ebx+PZ_REC_OFF],dword [ebx+PZ_REC_OFF+4],0,FILE_BEGIN
 test eax,eax
 jz .done
 invoke ReadFile,[hZip],pzLocalHdr,30,addr got,0
 test eax,eax
 jz .done
 cmp [got],30
 jne .done
 cmp dword [pzLocalHdr],04034B50h
 jne .done
 movzx eax,word [pzLocalHdr+26]
 movzx edx,word [pzLocalHdr+28]
 add eax,edx
 add eax,30
 mov ecx,[ebx+PZ_REC_OFF]
 mov edx,[ebx+PZ_REC_OFF+4]
 add ecx,eax
 adc edx,0
 mov [dataLo],ecx
 mov [dataHi],edx
 invoke SetFilePointerEx,[hZip],ecx,edx,0,FILE_BEGIN
 test eax,eax
 jz .done
 ; Open output file if destPathW != 0.
 cmp [destPathW],0
 je .allocBufs
 invoke CreateFileW,[destPathW],GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .done
 mov [hOut],eax
.allocBufs:
 invoke GetProcessHeap
 invoke HeapAlloc,eax,0,INF_INBUF_SIZE
 test eax,eax
 jz .done
 mov [inBuf],eax
 stdcall EzCrcInit
 cmp dword [ebx+PZ_REC_METH],0
 jne .deflated
 ; ---- Stored entry: direct streaming copy with CRC-32 verification ----
 mov eax,[ebx+PZ_REC_SIZE]
 mov [remLo],eax
 mov eax,[ebx+PZ_REC_SIZE+4]
 mov [remHi],eax
 mov [st.crc],-1
 mov [st.outUsed],0
.storeLoop:
 mov eax,[remLo]
 or eax,[remHi]
 jz .storeDone
 cmp [engineCancel],0
 jne .done
 cmp [modCancel],0
 jne .done
 mov eax,INF_INBUF_SIZE
 cmp [remHi],0
 jne .storeRead
 cmp [remLo],eax
 jae .storeRead
 mov eax,[remLo]
.storeRead:
 mov [chunk],eax
 invoke ReadFile,[hZip],[inBuf],eax,addr got,0
 test eax,eax
 jz .done
 mov eax,[got]
 test eax,eax
 jz .done
 mov [chunk],eax
 stdcall EzCrcUpdate,[st.crc],[inBuf],eax
 mov [st.crc],eax
 cmp [hOut],-1
 je .storeMem
 invoke WriteFile,[hOut],[inBuf],[chunk],addr written,0
 test eax,eax
 jz .done
 mov eax,[written]
 cmp eax,[chunk]
 jne .done
 jmp .storeAdv
.storeMem:
 mov edi,[outMem]
 add edi,[st.outUsed]
 mov esi,[inBuf]
 mov ecx,[chunk]
 add [st.outUsed],ecx
 rep movsb
.storeAdv:
 mov eax,[chunk]
 sub [remLo],eax
 sbb [remHi],0
 jmp .storeLoop
.storeDone:
 mov eax,[st.crc]
 not eax
 cmp eax,[ebx+PZ_REC_CRC]
 jne .done
 mov [result],1
 jmp .done
.deflated:
 invoke GetProcessHeap
 invoke HeapAlloc,eax,8,INF_WIN_SIZE
 test eax,eax
 jz .done
 mov [outWin],eax
 lea edi,[st]
 xor eax,eax
 mov ecx,sizeof.INF_STATE/4
 rep stosd
 mov eax,[hZip]
 mov [st.hFile],eax
 mov eax,[hOut]
 mov [st.outFile],eax
 mov [st.hHash],0
 mov eax,[inBuf]
 mov [st.inBuf],eax
 mov eax,[outWin]
 mov [st.outWin],eax
 mov eax,[outMem]
 mov [st.outMem],eax
 mov eax,[outLimit]
 mov [st.outLimit],eax
 mov [st.crc],-1
 mov eax,[ebx+PZ_REC_COMP]
 mov [st.compLo],eax
 mov eax,[ebx+PZ_REC_COMP+4]
 mov [st.compHi],eax
 stdcall InfRun,addr st
 test eax,eax
 jz .done
 mov eax,[st.wroteLo]
 cmp eax,[ebx+PZ_REC_SIZE]
 jne .done
 mov eax,[st.wroteHi]
 cmp eax,[ebx+PZ_REC_SIZE+4]
 jne .done
 mov eax,[st.crc]
 not eax
 cmp eax,[ebx+PZ_REC_CRC]
 jne .done
 mov [result],1
.done:
 stdcall FreeMem,[outWin]
 stdcall FreeMem,[inBuf]
 cmp [hOut],-1
 je .closeZip
 invoke CloseHandle,[hOut]
 cmp [result],0
 jne .closeZip
 cmp [destPathW],0
 je .closeZip
 invoke DeleteFileW,[destPathW]
.closeZip:
 cmp [hZip],-1
 je .return
 invoke CloseHandle,[hZip]
.return:
 mov eax,[result]
 ret
endp

; Stream-verify CRC-32 and SHA-1 of one indexed ZIP entry without writing to disk.
proc PzVerifyEntrySha1 uses ebx esi edi,index,expectedSha1A
 locals
  st       INF_STATE
  hZip     dd ?
  hProv    dd ?
  hHash    dd ?
  inBuf    dd ?
  outWin   dd ?
  got      dd ?
  remLo    dd ?
  remHi    dd ?
  chunk    dd ?
  size     dd ?
  digest   rb 20
  hexOut   rb 41
  result   dd ?
 endl
 mov [hZip],-1
 mov [hProv],0
 mov [hHash],0
 mov [inBuf],0
 mov [outWin],0
 mov [result],0
 mov eax,[index]
 cmp eax,[pkZipCount]
 jae .done
 imul ebx,eax,PZ_REC_STRIDE
 add ebx,pkZipRecords
 cmp dword [ebx+PZ_REC_DIR],0
 jne .done
 invoke CryptAcquireContextW,addr hProv,0,0,24,0F0000000h
 test eax,eax
 jz .done
 invoke CryptCreateHash,[hProv],8004h,0,0,addr hHash
 test eax,eax
 jz .done
 invoke CreateFileW,pkArchive,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .done
 mov [hZip],eax
 invoke SetFilePointerEx,[hZip],dword [ebx+PZ_REC_OFF],dword [ebx+PZ_REC_OFF+4],0,FILE_BEGIN
 test eax,eax
 jz .done
 invoke ReadFile,[hZip],pzLocalHdr,30,addr got,0
 test eax,eax
 jz .done
 cmp [got],30
 jne .done
 cmp dword [pzLocalHdr],04034B50h
 jne .done
 movzx eax,word [pzLocalHdr+26]
 movzx edx,word [pzLocalHdr+28]
 add eax,edx
 add eax,30
 mov ecx,[ebx+PZ_REC_OFF]
 mov edx,[ebx+PZ_REC_OFF+4]
 add ecx,eax
 adc edx,0
 invoke SetFilePointerEx,[hZip],ecx,edx,0,FILE_BEGIN
 test eax,eax
 jz .done
 invoke GetProcessHeap
 invoke HeapAlloc,eax,0,INF_INBUF_SIZE
 test eax,eax
 jz .done
 mov [inBuf],eax
 stdcall EzCrcInit
 cmp dword [ebx+PZ_REC_METH],0
 jne .deflated
 mov eax,[ebx+PZ_REC_SIZE]
 mov [remLo],eax
 mov eax,[ebx+PZ_REC_SIZE+4]
 mov [remHi],eax
 mov [st.crc],-1
.storeLoop:
 mov eax,[remLo]
 or eax,[remHi]
 jz .storeDone
 cmp [engineCancel],0
 jne .done
 cmp [modCancel],0
 jne .done
 mov eax,INF_INBUF_SIZE
 cmp [remHi],0
 jne .storeRead
 cmp [remLo],eax
 jae .storeRead
 mov eax,[remLo]
.storeRead:
 invoke ReadFile,[hZip],[inBuf],eax,addr got,0
 test eax,eax
 jz .done
 mov eax,[got]
 test eax,eax
 jz .done
 mov [chunk],eax
 stdcall EzCrcUpdate,[st.crc],[inBuf],eax
 mov [st.crc],eax
 invoke CryptHashData,[hHash],[inBuf],[chunk],0
 test eax,eax
 jz .done
 mov eax,[chunk]
 sub [remLo],eax
 sbb [remHi],0
 jmp .storeLoop
.storeDone:
 mov eax,[st.crc]
 not eax
 cmp eax,[ebx+PZ_REC_CRC]
 jne .done
 jmp .checkHash
.deflated:
 invoke GetProcessHeap
 invoke HeapAlloc,eax,8,INF_WIN_SIZE
 test eax,eax
 jz .done
 mov [outWin],eax
 lea edi,[st]
 xor eax,eax
 mov ecx,sizeof.INF_STATE/4
 rep stosd
 mov eax,[hZip]
 mov [st.hFile],eax
 mov [st.outFile],-1
 mov eax,[hHash]
 mov [st.hHash],eax
 mov eax,[inBuf]
 mov [st.inBuf],eax
 mov eax,[outWin]
 mov [st.outWin],eax
 mov [st.crc],-1
 mov eax,[ebx+PZ_REC_COMP]
 mov [st.compLo],eax
 mov eax,[ebx+PZ_REC_COMP+4]
 mov [st.compHi],eax
 stdcall InfRun,addr st
 test eax,eax
 jz .done
 mov eax,[st.wroteLo]
 cmp eax,[ebx+PZ_REC_SIZE]
 jne .done
 mov eax,[st.wroteHi]
 cmp eax,[ebx+PZ_REC_SIZE+4]
 jne .done
 mov eax,[st.crc]
 not eax
 cmp eax,[ebx+PZ_REC_CRC]
 jne .done
.checkHash:
 mov [size],20
 invoke CryptGetHashParam,[hHash],2,addr digest,addr size,0
 test eax,eax
 jz .done
 cmp [size],20
 jne .done
 lea esi,[digest]
 lea edi,[hexOut]
 mov ecx,20
.toHex:
 lodsb
 movzx edx,al
 shr edx,4
 mov dl,[cHex+edx]
 mov [edi],dl
 and eax,15
 mov dl,[cHex+eax]
 mov [edi+1],dl
 add edi,2
 loop .toHex
 mov byte [edi],0
 invoke lstrcmpiA,addr hexOut,[expectedSha1A]
 test eax,eax
 jnz .done
 mov [result],1
.done:
 stdcall FreeMem,[outWin]
 stdcall FreeMem,[inBuf]
 cmp [hZip],-1
 je .closeHash
 invoke CloseHandle,[hZip]
.closeHash:
 cmp [hHash],0
 je .closeProv
 invoke CryptDestroyHash,[hHash]
.closeProv:
 cmp [hProv],0
 je .return
 invoke CryptReleaseContext,[hProv],0
.return:
 mov eax,[result]
 ret
endp
