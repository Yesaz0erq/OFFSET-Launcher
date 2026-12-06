; Prism-Launcher inspired Modrinth local mod identification, batch update check,
; one-click update, and version upgrade/downgrade engine (pure Modrinth + MCIM).

MU_VALID    = 0
MU_SHA1     = 4
MU_PROJECT  = 48
MU_CUR_ID   = 112
MU_CUR_VER  = 176
MU_UPD_ID   = 240
MU_UPD_VER  = 304
MU_UPD_NAME = 368
MU_UPD_SHA1 = 624
MU_UPD_URL  = 672
MU_SIZE     = 2720

MU_SWITCH_MAX = 48

section '.mupd' data readable writeable
muCheckedCount  dd 0
muUpdateCount   dd 0
muIdentifiedCnt dd 0
muSwitchLocal   dd -1
muSwitchCount   dd 0
muSwitchSel     dd -1
muSwitchAllMc   dd 0
muResp          dd 0
muCtx           dd 0
muRoot          dd 0

muUrlVerFiles      du 'https://api.modrinth.com/v2/version_files',0
muUrlVerFilesMir   du 'https://mod.mcimirror.top/modrinth/v2/version_files',0
muUrlUpdate        du 'https://api.modrinth.com/v2/version_files/update',0
muUrlUpdateMir     du 'https://mod.mcimirror.top/modrinth/v2/version_files/update',0
muUrlSingleHash    db 'https://api.modrinth.com/v2/version_file/',0
muUrlSingleHashMir db 'https://mod.mcimirror.top/modrinth/v2/version_file/',0
muAlgoSuffix       db '?algorithm=sha1',0
muVerAllSuffix     db '/version?include_changelog=false',0
muVerLoadersParam  db '&loaders=',0
muVerGamesParam    db '&game_versions=',0
muJsonHashesOpen   db '{"hashes":[',0
muJsonAlgoClose    db '],"algorithm":"sha1"}',0
muJsonUpdateMid    db '],"algorithm":"sha1","loaders":["',0
muJsonUpdateGame   db '"],"game_versions":["',0
muJsonUpdateClose  db '"]}',0
muTagCur           db '[当前] ',0
muTagUp            db '[升级] ',0
muTagDown          db '[降级] ',0
muTagSwitch        db '[切换] ',0
muMcOpen           db ' (',0
muMcClose          db ')',0
muStatusChecking   db '正在检查本地模组更新…',0
muStatusCheckedFmt db '模组检查完成：已识别 %u 个，%u 个可更新。',0
muStatusNoMods     db '当前目录没有本地模组。',0
muStatusNoUpdates  db '所有已识别模组均已是最新版本。',0
muStatusUpdatedFmt db '已更新 %u 个模组，旧版本已移入 mods/.offset-trash。',0
muStatusFetching   db '正在读取该模组的可用版本…',0
muStatusSwitchList db '已读取 %u 个版本，可选择升级或降级。',0
muStatusNotFound   db '未在 Modrinth 找到该本地模组的版本信息。',0
muStatusSwitched   db '模组版本切换完成，旧版本已移入 mods/.offset-trash。',0
muStatusSameVer    db '该版本与当前已安装文件相同，无需切换。',0

muSwitchProject rb 64
muSwitchCurId   rb 64
muSwitchCurVer  rb 64
muSwitchCurSha1 rb 48
muBody          rb 8192
muUrlA          rb 8192
muUrlW          rw 8192
muTmpA          rb 512
muStatusBuf     rb 256
muItems         rb MU_SIZE*MOD_MAX_LOCAL
muSwitchFiles   rb MF_SIZE*MU_SWITCH_MAX

section '.mupc' code readable executable
 nop

proc ModUpdateReset uses edi
 mov [muCheckedCount],0
 mov [muUpdateCount],0
 mov [muIdentifiedCnt],0
 mov edi,muItems
 xor eax,eax
 mov ecx,(MU_SIZE*MOD_MAX_LOCAL)/4
 rep stosd
 ret
endp

proc ModSwitchReset uses edi
 mov [muSwitchLocal],-1
 mov [muSwitchCount],0
 mov [muSwitchSel],-1
 mov byte [muSwitchProject],0
 mov byte [muSwitchCurId],0
 mov byte [muSwitchCurVer],0
 mov byte [muSwitchCurSha1],0
 mov edi,muSwitchFiles
 xor eax,eax
 mov ecx,(MF_SIZE*MU_SWITCH_MAX)/4
 rep stosd
 ret
endp

proc MuClose
 cmp [muCtx],0
 je .resp
 stdcall JsonFree,[muCtx]
 mov [muCtx],0
.resp:
 stdcall FreeMem,[muResp]
 mov [muResp],0
 mov [muRoot],0
 ret
endp

; POST JSON to official URL with automatic MCIM mirror fallback.
proc MuPostFallback,urlOfficialW,urlMirrorW,bodyA
 stdcall MuClose
 cmp [modCancel],0
 jne .bad
 cmp [engineCancel],0
 jne .bad
 stdcall HttpRequest,[urlOfficialW],mrMethodPost,mrPostHeader,[bodyA]
 mov [muResp],eax
 test eax,eax
 jz .mirror
 cmp [httpStatus],200
 je .parse
.mirror:
 cmp [modCancel],0
 jne .bad
 cmp [engineCancel],0
 jne .bad
 stdcall MuClose
 stdcall HttpRequest,[urlMirrorW],mrMethodPost,mrPostHeader,[bodyA]
 mov [muResp],eax
 test eax,eax
 jz .bad
 cmp [httpStatus],200
 jne .bad
.parse:
 cmp [modCancel],0
 jne .bad
 stdcall JsonParse,[muResp]
 test eax,eax
 jz .bad
 mov [muCtx],eax
 stdcall JsonRoot,eax
 mov [muRoot],eax
 mov eax,1
 ret
.bad:
 stdcall MuClose
 xor eax,eax
 ret
endp

; GET JSON from official+suffix with automatic MCIM mirror+suffix fallback.
proc MuGetFallback,prefixOfficialA,prefixMirrorA,suffixA
 stdcall MuClose
 cmp [modCancel],0
 jne .bad
 cmp [engineCancel],0
 jne .bad
 invoke lstrcpyA,muUrlA,[prefixOfficialA]
 stdcall ModAppend,muUrlA,8192,[suffixA]
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,8,muUrlA,-1,muUrlW,8192
 test eax,eax
 jz .bad
 stdcall HttpRequest,muUrlW,0,mrHeader,0
 mov [muResp],eax
 test eax,eax
 jz .mirror
 cmp [httpStatus],200
 je .parse
 cmp [httpStatus],404
 je .bad
.mirror:
 cmp [modCancel],0
 jne .bad
 cmp [engineCancel],0
 jne .bad
 stdcall MuClose
 invoke lstrcpyA,muUrlA,[prefixMirrorA]
 stdcall ModAppend,muUrlA,8192,[suffixA]
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,8,muUrlA,-1,muUrlW,8192
 test eax,eax
 jz .bad
 stdcall HttpRequest,muUrlW,0,mrHeader,0
 mov [muResp],eax
 test eax,eax
 jz .bad
 cmp [httpStatus],200
 jne .bad
.parse:
 cmp [modCancel],0
 jne .bad
 stdcall JsonParse,[muResp]
 test eax,eax
 jz .bad
 mov [muCtx],eax
 stdcall JsonRoot,eax
 mov [muRoot],eax
 mov eax,1
 ret
.bad:
 stdcall MuClose
 xor eax,eax
 ret
endp

; Compute and cache SHA-1 of local mod [index].
proc MuHashLocal uses ebx,index
 local pathW[2048]:WORD
 mov eax,[index]
 cmp eax,[modLocalCount]
 jae .bad
 imul ebx,eax,MU_SIZE
 add ebx,muItems
 cmp byte [ebx+MU_SHA1],0
 jne .ok
 stdcall ModLocalPath,[index],addr pathW
 test eax,eax
 jz .bad
 lea eax,[ebx+MU_SHA1]
 stdcall Sha1File,addr pathW,eax
 test eax,eax
 jz .bad
.ok:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Extract primary file metadata from Modrinth version JSON object [verObj] into [rec] (MF_*).
; Returns 1 on valid Modrinth JAR file, 0 otherwise.
proc MuExtractPrimaryFile uses ebx esi edi,ctx,verObj,rec
 locals
  files dd ?
  cnt dd ?
  i dd ?
  fObj dd ?
  chosen dd ?
 endl
 stdcall JsonGet,[ctx],[verObj],mrKFiles
 mov [files],eax
 stdcall JsonCount,[ctx],eax
 test eax,eax
 jz .bad
 cmp eax,64
 ja .bad
 mov [cnt],eax
 mov [chosen],0
 mov [i],0
.findPrimary:
 mov eax,[i]
 cmp eax,[cnt]
 jae .useChosen
 stdcall JsonAt,[ctx],[files],eax
 mov [fObj],eax
 cmp [chosen],0
 jne .chkPrim
 mov [chosen],eax
.chkPrim:
 stdcall JsonGet,[ctx],[fObj],mrKPrimary
 stdcall JsonBool,[ctx],eax
 cmp eax,1
 jne .nextFile
 mov eax,[fObj]
 mov [chosen],eax
 jmp .useChosen
.nextFile:
 inc [i]
 jmp .findPrimary
.useChosen:
 mov esi,[chosen]
 test esi,esi
 jz .bad
 mov ebx,[rec]
 stdcall JsonGet,[ctx],esi,mrKFilename
 lea edi,[ebx+MF_NAME]
 stdcall MrCopy,[ctx],eax,edi,256
 test eax,eax
 jle .bad
 stdcall ModSafeFilename,edi
 test eax,eax
 jz .bad
 stdcall JsonGet,[ctx],esi,mrKUrl
 lea edi,[ebx+MF_URL]
 stdcall MrCopy,[ctx],eax,edi,2048
 test eax,eax
 jle .bad
 stdcall ModTrustedUrl,edi,0
 test eax,eax
 jz .bad
 stdcall JsonGet,[ctx],esi,mrKHashes
 stdcall JsonGet,[ctx],eax,mrKSha1
 lea edi,[ebx+MF_SHA1]
 stdcall MrCopy,[ctx],eax,edi,64
 stdcall ModIsSha1,edi
 test eax,eax
 jz .bad
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Batch identify all local mods via Modrinth SHA-1 lookup & check updates for (mcVerA, loaderA).
proc ModCheckUpdates uses ebx esi edi,mcVerA,loaderA
 locals
  startIdx dd ?
  batchCnt dd ?
  i dd ?
  obj dd ?
  canUpdate dd ?
  tmpFile rb MF_SIZE
 endl
 stdcall ModUpdateReset
 stdcall ModsScan
 cmp [modLocalCount],0
 jne .haveMods
 stdcall SetStatusA,muStatusNoMods
 mov eax,1
 ret
.haveMods:
 stdcall SetStatusA,muStatusChecking
 ; Check whether (mcVerA, loaderA) is a valid modded filter for /version_files/update.
 mov [canUpdate],0
 cmp [mcVerA],0
 je .hashAll
 mov esi,[mcVerA]
 cmp byte [esi],0
 je .hashAll
 cmp [loaderA],0
 je .hashAll
 invoke lstrcmpA,[loaderA],mrFabric
 test eax,eax
 jz .updOk
 invoke lstrcmpA,[loaderA],mrForge
 test eax,eax
 jz .updOk
 invoke lstrcmpA,[loaderA],mrNeoForge
 test eax,eax
 jz .updOk
 invoke lstrcmpA,[loaderA],mrQuilt
 test eax,eax
 jnz .hashAll
.updOk:
 mov [canUpdate],1
.hashAll:
 xor esi,esi
.hashLoop:
 cmp esi,[modLocalCount]
 jae .batches
 cmp [modCancel],0
 jne .cancel
 cmp [engineCancel],0
 jne .cancel
 stdcall MuHashLocal,esi
 inc esi
 jmp .hashLoop
.batches:
 mov [startIdx],0
.batchLoop:
 mov eax,[startIdx]
 cmp eax,[modLocalCount]
 jae .finished
 cmp [modCancel],0
 jne .cancel
 cmp [engineCancel],0
 jne .cancel
 ; Build batch of up to 48 hashed local mods.
 mov [batchCnt],0
 invoke lstrcpyA,muBody,muJsonHashesOpen
 mov esi,[startIdx]
.buildHashList:
 cmp esi,[modLocalCount]
 jae .sendIdentify
 cmp [batchCnt],48
 jae .sendIdentify
 imul ebx,esi,MU_SIZE
 add ebx,muItems
 cmp byte [ebx+MU_SHA1],0
 je .nextHashAdd
 cmp [batchCnt],0
 je .noComma1
 stdcall ModAppend,muBody,8192,mrTransComma
.noComma1:
 stdcall ModAppend,muBody,8192,mrTransQuote
 lea eax,[ebx+MU_SHA1]
 stdcall ModAppend,muBody,8192,eax
 stdcall ModAppend,muBody,8192,mrTransQuote
 inc [batchCnt]
.nextHashAdd:
 inc esi
 jmp .buildHashList
.sendIdentify:
 mov edi,esi ; end index of this batch
 cmp [batchCnt],0
 je .advanceBatch
 stdcall ModAppend,muBody,8192,muJsonAlgoClose
 stdcall MuPostFallback,muUrlVerFiles,muUrlVerFilesMir,muBody
 test eax,eax
 jz .advanceBatch
 ; Parse returned { "<sha1>": { "id": ..., "project_id": ..., "version_number": ... } }
 mov esi,[startIdx]
.parseIdLoop:
 cmp esi,edi
 jae .afterIdentify
 imul ebx,esi,MU_SIZE
 add ebx,muItems
 cmp byte [ebx+MU_SHA1],0
 je .nextParseId
 lea eax,[ebx+MU_SHA1]
 stdcall JsonGet,[muCtx],[muRoot],eax
 test eax,eax
 jz .markUnknown
 mov [obj],eax
 stdcall JsonGet,[muCtx],eax,mrKProject
 lea edx,[ebx+MU_PROJECT]
 stdcall MrCopy,[muCtx],eax,edx,64
 test eax,eax
 jle .markUnknown
 stdcall JsonGet,[muCtx],[obj],mrKId
 lea edx,[ebx+MU_CUR_ID]
 stdcall MrCopy,[muCtx],eax,edx,64
 stdcall JsonGet,[muCtx],[obj],mrKNumber
 lea edx,[ebx+MU_CUR_VER]
 stdcall MrCopy,[muCtx],eax,edx,64
 mov dword [ebx+MU_VALID],1
 inc [muIdentifiedCnt]
 jmp .nextParseId
.markUnknown:
 mov dword [ebx+MU_VALID],3
.nextParseId:
 inc esi
 jmp .parseIdLoop
.afterIdentify:
 stdcall MuClose
 cmp [canUpdate],0
 je .advanceBatch
 ; Phase 2 for this batch: POST /v2/version_files/update
 mov [batchCnt],0
 invoke lstrcpyA,muBody,muJsonHashesOpen
 mov esi,[startIdx]
.buildUpdList:
 cmp esi,edi
 jae .sendUpdate
 imul ebx,esi,MU_SIZE
 add ebx,muItems
 cmp dword [ebx+MU_VALID],1
 jne .nextUpdAdd
 cmp [batchCnt],0
 je .noComma2
 stdcall ModAppend,muBody,8192,mrTransComma
.noComma2:
 stdcall ModAppend,muBody,8192,mrTransQuote
 lea eax,[ebx+MU_SHA1]
 stdcall ModAppend,muBody,8192,eax
 stdcall ModAppend,muBody,8192,mrTransQuote
 inc [batchCnt]
.nextUpdAdd:
 inc esi
 jmp .buildUpdList
.sendUpdate:
 cmp [batchCnt],0
 je .advanceBatch
 stdcall ModAppend,muBody,8192,muJsonUpdateMid
 stdcall ModAppend,muBody,8192,[loaderA]
 stdcall ModAppend,muBody,8192,muJsonUpdateGame
 stdcall ModAppend,muBody,8192,[mcVerA]
 stdcall ModAppend,muBody,8192,muJsonUpdateClose
 stdcall MuPostFallback,muUrlUpdate,muUrlUpdateMir,muBody
 test eax,eax
 jz .advanceBatch
 mov esi,[startIdx]
.parseUpdLoop:
 cmp esi,edi
 jae .closeUpd
 imul ebx,esi,MU_SIZE
 add ebx,muItems
 cmp dword [ebx+MU_VALID],1
 jne .nextParseUpd
 lea eax,[ebx+MU_SHA1]
 stdcall JsonGet,[muCtx],[muRoot],eax
 test eax,eax
 jz .nextParseUpd
 mov [obj],eax
 stdcall MuExtractPrimaryFile,[muCtx],[obj],addr tmpFile
 test eax,eax
 jz .nextParseUpd
 ; Only flag update if SHA-1 differs from installed file!
 lea eax,[ebx+MU_SHA1]
 lea edx,[tmpFile+MF_SHA1]
 invoke lstrcmpiA,eax,edx
 test eax,eax
 jz .nextParseUpd
 stdcall JsonGet,[muCtx],[obj],mrKId
 lea edx,[ebx+MU_UPD_ID]
 stdcall MrCopy,[muCtx],eax,edx,64
 stdcall JsonGet,[muCtx],[obj],mrKNumber
 lea edx,[ebx+MU_UPD_VER]
 stdcall MrCopy,[muCtx],eax,edx,64
 lea edx,[ebx+MU_UPD_NAME]
 invoke lstrcpyA,edx,addr tmpFile+MF_NAME
 lea edx,[ebx+MU_UPD_SHA1]
 invoke lstrcpyA,edx,addr tmpFile+MF_SHA1
 lea edx,[ebx+MU_UPD_URL]
 invoke lstrcpyA,edx,addr tmpFile+MF_URL
 mov dword [ebx+MU_VALID],2
 inc [muUpdateCount]
.nextParseUpd:
 inc esi
 jmp .parseUpdLoop
.closeUpd:
 stdcall MuClose
.advanceBatch:
 mov [startIdx],edi
 jmp .batchLoop
.finished:
 stdcall MuClose
 mov eax,[modLocalCount]
 mov [muCheckedCount],eax
 stdcall LangTrA,muStatusCheckedFmt
 cinvoke wsprintfA,muStatusBuf,eax,[muIdentifiedCnt],[muUpdateCount]
 stdcall SetStatusA,muStatusBuf
 mov eax,1
 ret
.cancel:
 stdcall MuClose
 stdcall SetStatusA,mlErrCancel
 xor eax,eax
 ret
endp

; Atomically replace local mod [localIndex] with downloaded & verified Modrinth JAR.
; Old JAR is moved into mods/.offset-trash (reversible); preserves .disabled state.
proc ModReplaceLocalFile uses ebx esi edi,localIndex,newNameA,newUrlA,newSha1A
 locals
  cached rw 2048
  target rw 2048
  nameW rw 280
  wasDisabled dd ?
  handle dd ?
  got dd ?
  sig dd ?
 endl
 mov eax,[localIndex]
 cmp eax,[modLocalCount]
 jae .badFile
 stdcall ModSafeFilename,[newNameA]
 test eax,eax
 jz .badFile
 stdcall ModIsSha1,[newSha1A]
 test eax,eax
 jz .badFile
 stdcall ModTrustedUrl,[newUrlA],0
 test eax,eax
 jz .badFile
 mov eax,[localIndex]
 imul eax,ML_SIZE
 mov eax,dword [modLocals+eax+ML_DISABLED]
 mov [wasDisabled],eax
 ; Download to .offset-mod-cache\<sha1>.jar and verify SHA-1 + ZIP header.
 stdcall ModsDataRoot,addr cached,2048
 test eax,eax
 jz .badFile
 invoke lstrcatW,addr cached,mlCacheSuffix
 invoke MultiByteToWideChar,65001,0,[newSha1A],-1,addr nameW,280
 invoke lstrcatW,addr cached,addr nameW
 invoke lstrcatW,addr cached,mlJar
 stdcall SetStatusA,mlStatusDownload
 stdcall HttpDownload,[newUrlA],addr cached,[newSha1A]
 test eax,eax
 jz .badDl
 cmp [modCancel],0
 jne .cancel
 stdcall VerifySha1,addr cached,[newSha1A]
 test eax,eax
 jz .badDl
 invoke CreateFileW,addr cached,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .badDl
 mov [handle],eax
 mov [sig],0
 mov [got],0
 invoke ReadFile,eax,addr sig,4,addr got,0
 mov esi,eax
 invoke CloseHandle,[handle]
 test esi,esi
 jz .badZip
 cmp [got],4
 jne .badZip
 cmp [sig],04034B50h
 je .buildTarget
 cmp [sig],06054B50h
 jne .badZip
.buildTarget:
 invoke MultiByteToWideChar,65001,8,[newNameA],-1,addr nameW,280
 test eax,eax
 jz .badFile
 stdcall ModsDataRoot,addr target,2048
 test eax,eax
 jz .badFile
 invoke lstrcatW,addr target,mlModsSuffix
 stdcall EnsureDirectory,addr target
 test eax,eax
 jz .badMove
 invoke lstrcatW,addr target,mlSlash
 invoke lstrcatW,addr target,addr nameW
 cmp [wasDisabled],0
 je .moveOld
 invoke lstrcatW,addr target,mlDisabled
.moveOld:
 ; Safely move old file into mods/.offset-trash first.
 stdcall ModsTrash,[localIndex]
 test eax,eax
 jz .badMove
 invoke MoveFileExW,addr cached,addr target,8
 test eax,eax
 jz .badMove
 mov eax,1
 ret
.badFile:
 stdcall SetStatusA,mlErrFile
 xor eax,eax
 ret
.badDl:
 stdcall SetStatusA,mlErrDownload
 xor eax,eax
 ret
.badZip:
 stdcall SetStatusA,mlErrZip
 xor eax,eax
 ret
.badMove:
 stdcall SetStatusA,mlErrMove
 xor eax,eax
 ret
.cancel:
 stdcall SetStatusA,mlErrCancel
 xor eax,eax
 ret
endp

; Update a single local mod (when MU_VALID == 2).
proc ModApplyUpdate uses ebx,localIndex
 mov eax,[localIndex]
 cmp eax,[modLocalCount]
 jae .none
 imul ebx,eax,MU_SIZE
 add ebx,muItems
 cmp dword [ebx+MU_VALID],2
 jne .none
 lea eax,[ebx+MU_UPD_NAME]
 lea ecx,[ebx+MU_UPD_URL]
 lea edx,[ebx+MU_UPD_SHA1]
 stdcall ModReplaceLocalFile,[localIndex],eax,ecx,edx
 test eax,eax
 jz .fail
 stdcall SetStatusA,muStatusSwitched
 mov eax,1
 ret
.none:
 stdcall SetStatusA,muStatusNoUpdates
 xor eax,eax
 ret
.fail:
 xor eax,eax
 ret
endp

; Update all local mods that have MU_VALID == 2.
proc ModApplyAllUpdates uses ebx esi
 local updated:DWORD
 mov [updated],0
 xor esi,esi
.loop:
 cmp esi,[modLocalCount]
 jae .done
 cmp [modCancel],0
 jne .done
 cmp [engineCancel],0
 jne .done
 imul ebx,esi,MU_SIZE
 add ebx,muItems
 cmp dword [ebx+MU_VALID],2
 jne .next
 lea eax,[ebx+MU_UPD_NAME]
 lea ecx,[ebx+MU_UPD_URL]
 lea edx,[ebx+MU_UPD_SHA1]
 stdcall ModReplaceLocalFile,esi,eax,ecx,edx
 test eax,eax
 jz .next
 mov dword [ebx+MU_VALID],1
 inc [updated]
.next:
 inc esi
 jmp .loop
.done:
 cmp [updated],0
 jne .report
 stdcall SetStatusA,muStatusNoUpdates
 xor eax,eax
 ret
.report:
 stdcall LangTrA,muStatusUpdatedFmt
 cinvoke wsprintfA,muStatusBuf,eax,[updated]
 stdcall SetStatusA,muStatusBuf
 mov eax,[updated]
 ret
endp

; Fetch Modrinth versions for installed local mod [localIndex] so user can upgrade or downgrade.
; If includeAllMc != 0, returns versions across ALL Minecraft versions for [loaderA] (useful after MC upgrade/downgrade).
proc ModFetchLocalVersions uses ebx esi edi,localIndex,mcVerA,loaderA,includeAllMc
 locals
  suffix rb 2048
  filter rb 512
  enc rb 1024
  cnt dd ?
  idx dd ?
  verObj dd ?
  rec dd ?
  gvList dd ?
  mcTag rb 64
  verNum rb 64
 endl
 stdcall ModSwitchReset
 mov eax,[localIndex]
 cmp eax,[modLocalCount]
 jae .notFound
 mov [muSwitchLocal],eax
 mov eax,[includeAllMc]
 mov [muSwitchAllMc],eax
 stdcall SetStatusA,muStatusFetching
 stdcall MuHashLocal,[localIndex]
 test eax,eax
 jz .notFound
 imul ebx,[localIndex],MU_SIZE
 add ebx,muItems
 lea eax,[ebx+MU_SHA1]
 invoke lstrcpyA,muSwitchCurSha1,eax
 ; If already identified, reuse project_id & cur version; else query /v2/version_file/<sha1>.
 cmp dword [ebx+MU_VALID],1
 je .haveId
 cmp dword [ebx+MU_VALID],2
 je .haveId
 invoke lstrcpyA,addr suffix,muSwitchCurSha1
 stdcall ModAppend,addr suffix,2048,muAlgoSuffix
 stdcall MuGetFallback,muUrlSingleHash,muUrlSingleHashMir,addr suffix
 test eax,eax
 jz .notFound
 stdcall JsonGet,[muCtx],[muRoot],mrKProject
 lea edx,[ebx+MU_PROJECT]
 stdcall MrCopy,[muCtx],eax,edx,64
 test eax,eax
 jle .notFound
 stdcall JsonGet,[muCtx],[muRoot],mrKId
 lea edx,[ebx+MU_CUR_ID]
 stdcall MrCopy,[muCtx],eax,edx,64
 stdcall JsonGet,[muCtx],[muRoot],mrKNumber
 lea edx,[ebx+MU_CUR_VER]
 stdcall MrCopy,[muCtx],eax,edx,64
 mov dword [ebx+MU_VALID],1
 stdcall MuClose
.haveId:
 lea eax,[ebx+MU_PROJECT]
 invoke lstrcpyA,muSwitchProject,eax
 lea eax,[ebx+MU_CUR_ID]
 invoke lstrcpyA,muSwitchCurId,eax
 lea eax,[ebx+MU_CUR_VER]
 invoke lstrcpyA,muSwitchCurVer,eax
 ; Build GET /v2/project/<project_id>/version?include_changelog=false[&loaders=...][&game_versions=...]
 invoke lstrcpyA,addr suffix,muSwitchProject
 stdcall ModAppend,addr suffix,2048,muVerAllSuffix
 cmp [loaderA],0
 je .chkGame
 mov esi,[loaderA]
 cmp byte [esi],0
 je .chkGame
 invoke lstrcmpA,esi,mrFabric
 test eax,eax
 jz .addLoader
 invoke lstrcmpA,esi,mrForge
 test eax,eax
 jz .addLoader
 invoke lstrcmpA,esi,mrNeoForge
 test eax,eax
 jz .addLoader
 invoke lstrcmpA,esi,mrQuilt
 test eax,eax
 jnz .chkGame
.addLoader:
 invoke lstrcpyA,addr filter,mrArrayOpen
 stdcall ModAppend,addr filter,512,[loaderA]
 stdcall ModAppend,addr filter,512,mrArrayClose
 stdcall ModUrlEncode,addr filter,addr enc,1024
 stdcall ModAppend,addr suffix,2048,muVerLoadersParam
 stdcall ModAppend,addr suffix,2048,addr enc
.chkGame:
 cmp [includeAllMc],0
 jne .fetchList
 cmp [mcVerA],0
 je .fetchList
 mov esi,[mcVerA]
 cmp byte [esi],0
 je .fetchList
 invoke lstrcpyA,addr filter,mrArrayOpen
 stdcall ModAppend,addr filter,512,[mcVerA]
 stdcall ModAppend,addr filter,512,mrArrayClose
 stdcall ModUrlEncode,addr filter,addr enc,1024
 stdcall ModAppend,addr suffix,2048,muVerGamesParam
 stdcall ModAppend,addr suffix,2048,addr enc
.fetchList:
 stdcall MuGetFallback,mrProjectBase,mrProjectMirror,addr suffix
 test eax,eax
 jz .notFound
 stdcall JsonCount,[muCtx],[muRoot]
 test eax,eax
 jz .emptyList
 cmp eax,2000
 jbe .cntOk
 mov eax,2000
.cntOk:
 mov [cnt],eax
 mov [idx],0
.verLoop:
 mov eax,[idx]
 cmp eax,[cnt]
 jae .listDone
 cmp [muSwitchCount],MU_SWITCH_MAX
 jae .listDone
 stdcall JsonAt,[muCtx],[muRoot],eax
 mov [verObj],eax
 imul edi,[muSwitchCount],MF_SIZE
 add edi,muSwitchFiles
 mov [rec],edi
 stdcall MuExtractPrimaryFile,[muCtx],[verObj],[rec]
 test eax,eax
 jz .nextVer
 stdcall JsonGet,[muCtx],[verObj],mrKId
 stdcall MrCopy,[muCtx],eax,[rec],64
 test eax,eax
 jle .nextVer
 stdcall JsonGet,[muCtx],[verObj],mrKNumber
 stdcall MrCopy,[muCtx],eax,addr verNum,64
 test eax,eax
 jle .nextVer
 ; Grab first game_version tag for display.
 mov byte [mcTag],0
 stdcall JsonGet,[muCtx],[verObj],mrKVersions
 stdcall JsonAt,[muCtx],eax,0
 stdcall MrCopy,[muCtx],eax,addr mcTag,64
 ; Determine tag: [当前] / [升级] / [降级]
 mov ebx,[rec]
 lea eax,[ebx+MF_SHA1]
 invoke lstrcmpiA,eax,muSwitchCurSha1
 test eax,eax
 jz .isCurrent
 invoke lstrcmpA,ebx,muSwitchCurId
 test eax,eax
 jz .isCurrent
 cmp byte [muSwitchCurVer],0
 je .isSwitch
 stdcall LdCompare,addr verNum,muSwitchCurVer
 test eax,eax
 jz .isSwitch
 jg .isUpgrade
 mov edx,muTagDown
 jmp .fmtTitle
.isUpgrade:
 mov edx,muTagUp
 jmp .fmtTitle
.isCurrent:
 mov edx,muTagCur
 jmp .fmtTitle
.isSwitch:
 mov edx,muTagSwitch
.fmtTitle:
 lea edi,[ebx+MF_TITLE]
 invoke lstrcpyA,edi,edx
 stdcall ModAppend,edi,320,addr verNum
 cmp byte [mcTag],0
 je .commitVer
 stdcall ModAppend,edi,320,muMcOpen
 stdcall ModAppend,edi,320,addr mcTag
 stdcall ModAppend,edi,320,muMcClose
.commitVer:
 inc [muSwitchCount]
.nextVer:
 inc [idx]
 jmp .verLoop
.listDone:
 stdcall MuClose
 cmp [muSwitchCount],0
 je .emptyList
 stdcall LangTrA,muStatusSwitchList
 cinvoke wsprintfA,muStatusBuf,eax,[muSwitchCount]
 stdcall SetStatusA,muStatusBuf
 mov eax,1
 ret
.emptyList:
 stdcall MuClose
 stdcall SetStatusA,mrMsgNoFiles
 xor eax,eax
 ret
.notFound:
 stdcall MuClose
 stdcall SetStatusA,muStatusNotFound
 xor eax,eax
 ret
endp

; Switch the active [muSwitchLocal] mod to target [fileIndex] in muSwitchFiles (upgrade or downgrade).
proc ModApplySwitch uses ebx,fileIndex
 mov eax,[fileIndex]
 cmp eax,[muSwitchCount]
 jae .bad
 mov ecx,[muSwitchLocal]
 cmp ecx,[modLocalCount]
 jae .bad
 imul ebx,eax,MF_SIZE
 add ebx,muSwitchFiles
 lea eax,[ebx+MF_SHA1]
 invoke lstrcmpiA,eax,muSwitchCurSha1
 test eax,eax
 jz .same
 lea eax,[ebx+MF_NAME]
 lea ecx,[ebx+MF_URL]
 lea edx,[ebx+MF_SHA1]
 stdcall ModReplaceLocalFile,[muSwitchLocal],eax,ecx,edx
 test eax,eax
 jz .bad
 stdcall SetStatusA,muStatusSwitched
 mov eax,1
 ret
.same:
 stdcall SetStatusA,muStatusSameVer
 xor eax,eax
 ret
.bad:
 xor eax,eax
 ret
endp
