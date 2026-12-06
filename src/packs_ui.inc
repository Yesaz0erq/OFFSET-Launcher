; Independent-instance modpack browser. Archive and instance paths stay beside EXE.
section '.puid' data readable writeable
packTab dd 0
packUiAction dd 0
packUiResult dd 0
packLocalCount dd 0
hPackQuery dd 0
hPackGame dd 0
hPackLoader dd 0
hPackProjects dd 0
hPackFiles dd 0
hPackLocal dd 0
hPackImportFolder dd 0
packImportReady dd 0
packImportFormat dd 0
packTempSkip dd 0
packRetryAction dd 0
packDeletePerm dd 0
packMsgDeleting db '正在删除整合包…',0
packImportCountsW rw 128
packUiControls dd 7 dup(0)
packKeyName db 'name',0
packKeyVersion db 'version',0
packKeyComplete db 'complete',0
packInstancesSuffix du '\instances',0
packCacheSuffix du '\downloads\packs',0
packMarkerSuffix du '\.offset-pack.json',0
packWildcard du '\*',0
packBackslash du '\',0
packIdentityFmt du '%u-%s-%s',0
packImportPrefix du 'import-',0
packImportNumbered du '%s (%u)',0
packCfFileUrlFmt du 'https://www.curseforge.com/projects/%u/files/%u',0
packCfProjUrlFmt du 'https://www.curseforge.com/projects/%u',0
packModsSubW du '\mods',0
packBulletFmtW du 2022h,' %s',13,10,0
packMoreFmtW du '... (+%u)',13,10,0
packMrExt du '.mrpack',0
packCfExt du '.zip',0
packFileFilter du 'Modrinth / CurseForge / Prism / MultiMC / MCBBS (*.mrpack;*.zip)',0,'*.mrpack;*.zip',0,'All files',0,'*.*',0,0
packFormatMr du 'Modrinth',0
packFormatCf du 'CurseForge',0
packFormatPrism du 'Prism / MultiMC',0
packFormatMcbbs du 'MCBBS',0
packFormatNames dd packFormatMr,packFormatCf,packFormatPrism,packFormatMcbbs
packPreviewSeparator du ' / ',0
packPreviewSpace du ' ',0
packRoot rw 1024
packCacheRoot rw 1024
packArchive rw 2048
packDestination rw 2048
packUiIdentity rw 256
packUiWide rw 2048
packUiWide2 rw 2048
packUiIdA rb 128
packUiFileIdA rb 128
packUiNameA rb 1024
packImportArchiveW rw 2048
packImportHashA rb 41
packImportNameW rw 256
packImportVersionW rw 384
packImportFolderW rw 128
packDeleteDirW rw 1024
packDeleteLeafW rw 260
packDeleteNameW rw 256
packBlockedPromptW rw 4096
packBlockedListW rw 2048
packBlockedLineW rw 384
packLocalNames rw 256*128
packLocalDirs rw 1024*128
packLocalVersions rb 128*128
packFind WIN32_FIND_DATAW
packOpen OPENFILENAME

section '.puic' code readable executable
 nop
proc PackUiInit uses esi edi
 invoke lstrlenW,iniPath
 cmp eax,990
 jae .invalid
 invoke lstrcpyW,packRoot,iniPath
 mov edi,packRoot
.findEnd:
 cmp word [edi],0
 je .back
 add edi,2
 jmp .findEnd
.back:
 cmp edi,packRoot
 jbe .invalid
 sub edi,2
 cmp word [edi],92
 jne .back
.suffix:
 mov word [edi],0
 invoke lstrcpyW,packCacheRoot,packRoot
 invoke lstrcpyW,packExtraModsRoot,packRoot
 invoke lstrcatW,packExtraModsRoot,pkExtraModsSuffix
 stdcall EnsureDirectory,packExtraModsRoot
 invoke lstrcatW,packRoot,packInstancesSuffix
 invoke lstrcatW,packCacheRoot,packCacheSuffix
 ret
.invalid:
 mov word [packRoot],0
 mov word [packCacheRoot],0
 mov word [packExtraModsRoot],0
 ret
endp
proc CreatePackControls uses esi
 stdcall PackUiInit
 stdcall NewControl,editClass,ES_AUTOHSCROLL,401,288,217,346,24
 mov [hPackQuery],eax
 mov [packUiControls],eax
 invoke SendMessageW,eax,EM_SETLIMITTEXT,120,0
 invoke SendMessageW,eax,1501h,0,sPackQueryCue
 stdcall NewControl,editClass,ES_AUTOHSCROLL,402,664,217,102,24
 mov [hPackGame],eax
 mov [packUiControls+4],eax
 invoke SendMessageW,eax,EM_SETLIMITTEXT,48,0
 invoke SendMessageW,eax,1501h,0,sPackGameCue
 stdcall NewControl,comboClass,CBS_DROPDOWNLIST+WS_VSCROLL,403,786,215,128,180
 mov [hPackLoader],eax
 mov [packUiControls+24],eax
 invoke SendMessageW,eax,CB_ADDSTRING,0,sPackLoaderAll
 xor esi,esi
.pkLoaders:
 invoke SendMessageA,[hPackLoader],CB_ADDSTRING,0,dword [modLoaderNames+esi*4]
 inc esi
 cmp esi,4
 jb .pkLoaders
 invoke SendMessageW,[hPackLoader],CB_SETCURSEL,0,0
 stdcall NewControl,listClass,LBS_NOTIFY+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,404,272,300,386,290
 mov [hPackProjects],eax
 mov [packUiControls+8],eax
 stdcall NewControl,listClass,LBS_NOTIFY+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,405,700,300,366,290
 mov [hPackFiles],eax
 mov [packUiControls+12],eax
 stdcall NewControl,listClass,LBS_NOTIFY+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,406,272,250,794,292
 mov [hPackLocal],eax
 mov [packUiControls+16],eax
 stdcall NewControl,editClass,ES_AUTOHSCROLL,407,452,416,598,24
 mov [hPackImportFolder],eax
 mov [packUiControls+20],eax
 invoke SendMessageW,eax,EM_SETLIMITTEXT,80,0
 stdcall CreateLiControls
 stdcall CreatePackExportControls
 ret
endp
proc HidePackControls uses esi
 xor esi,esi
.loop:
 invoke ShowWindow,dword [packUiControls+esi*4],SW_HIDE
 inc esi
 cmp esi,7
 jb .loop
 stdcall HideLiControls
 stdcall HidePackExportControls
 ret
endp
proc EnablePackControls uses esi,enabled
 xor esi,esi
.loop:
 invoke EnableWindow,dword [packUiControls+esi*4],[enabled]
 inc esi
 cmp esi,7
 jb .loop
 stdcall EnableLiControls,[enabled]
 stdcall EnablePackExportControls,[enabled]
 ret
endp
proc ShowPackControls
 cmp [detailActive],0
 jne .detail
 cmp [packTab],0
 jne .local
 invoke ShowWindow,[hPackQuery],SW_SHOW
 invoke ShowWindow,[hPackGame],SW_SHOW
 invoke ShowWindow,[hPackLoader],SW_SHOW
 invoke ShowWindow,[hPackProjects],SW_SHOW
 invoke ShowWindow,[hPackFiles],SW_SHOW
 ret
.local:
 cmp [packTab],4
 je .export
 cmp [packTab],3
 je .fullImport
 cmp [packTab],2
 je .import
 cmp [busy],0
 jne .showLocal
 stdcall PackScanLocal
.showLocal:
 invoke ShowWindow,[hPackLocal],SW_SHOW
 ret
.import:
 cmp [packImportReady],0
 je .done
 invoke ShowWindow,[hPackImportFolder],SW_SHOW
.done:
 ret
.fullImport:
 stdcall ShowLiControls
 ret
.export:
 stdcall ShowPackExportControls
 ret
.detail:
 stdcall ShowDetailControls
 ret
endp
proc PackClearResults
 mov [packProjectCount],0
 mov [packFileCount],0
 mov [packTotal],0
 mov [packSelectedProject],-1
 mov [packSelectedFile],-1
 invoke SendMessageW,[hPackProjects],LB_RESETCONTENT,0,0
 invoke SendMessageW,[hPackFiles],LB_RESETCONTENT,0,0
 ret
endp
proc PackBeginSearch
 cmp [busy],0
 jne .done
 mov [packProvider],0
if defined OFFSET_BROWSE_DEFAULTS
 mov [packDefaultAttempted],1
end if
 invoke GetWindowTextW,[hPackQuery],packUiWide,2048
 invoke WideCharToMultiByte,65001,0,packUiWide,-1,packQuery,512,0,0
 test eax,eax
 jz .done
 invoke GetWindowTextA,[hPackGame],packGameVersion,64
 mov byte [packLoader],0
 invoke SendMessageW,[hPackLoader],CB_GETCURSEL,0,0
 cmp eax,1
 jb .loaderAll
 cmp eax,4
 ja .loaderAll
 dec eax
 invoke lstrcpyA,packLoader,dword [modLoaderNames+eax*4]
.loaderAll:
 stdcall PackClearResults
 mov [packUiResult],0
 mov [packUiAction],1
 stdcall StartWorker,PackWorker
.done:
 ret
endp
proc PackBuildPaths uses ebx esi
 cmp word [packRoot],0
 je .bad
 cmp word [packCacheRoot],0
 je .bad
 cmp [packProvider],1
 ja .bad
 mov eax,[packSelectedProject]
 cmp eax,[packProjectCount]
 jae .bad
 imul eax,MP_SIZE
 add eax,packProjects
 invoke lstrcpyA,packUiIdA,eax
 stdcall VersionsSafeId,packUiIdA
 test eax,eax
 jz .bad
 mov eax,[packSelectedFile]
 cmp eax,[packFileCount]
 jae .bad
 imul eax,MF_SIZE
 add eax,packFiles
 invoke lstrcpyA,packUiFileIdA,eax
 stdcall VersionsSafeId,packUiFileIdA
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,0,packUiIdA,-1,packUiWide,2048
 invoke MultiByteToWideChar,65001,0,packUiFileIdA,-1,packUiWide2,2048
 cinvoke wsprintfW,packUiIdentity,packIdentityFmt,[packProvider],packUiWide,packUiWide2
 invoke lstrcpyW,packDestination,packRoot
 invoke lstrcatW,packDestination,packBackslash
 invoke lstrcatW,packDestination,packUiIdentity
 invoke lstrcpyW,packArchive,packCacheRoot
 invoke lstrcatW,packArchive,packBackslash
 invoke lstrcatW,packArchive,packUiIdentity
 mov eax,packMrExt
 cmp [packProvider],0
 je @f
 mov eax,packCfExt
@@:
 invoke lstrcatW,packArchive,eax
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp
proc PackImportLocal uses edi
 cmp [busy],0
 jne .done
 cmp word [packRoot],0
 je .done
 ; Keep an existing preview when the chooser is cancelled.
 mov word [packUiWide2],0
 mov edi,packOpen
 xor eax,eax
 mov ecx,sizeof.OPENFILENAME/4
 rep stosd
 mov [packOpen.lStructSize],sizeof.OPENFILENAME
 mov eax,[hWnd]
 mov [packOpen.hwndOwner],eax
 mov [packOpen.lpstrFilter],packFileFilter
 mov [packOpen.lpstrFile],packUiWide2
 mov [packOpen.nMaxFile],2048
 mov [packOpen.Flags],OFN_FILEMUSTEXIST+OFN_PATHMUSTEXIST+OFN_NOCHANGEDIR+OFN_EXPLORER
 invoke GetOpenFileNameW,packOpen
 test eax,eax
 jz .done
 invoke lstrcpyW,packImportArchiveW,packUiWide2
 mov [packImportReady],0
 mov [pkBlockedCount],0
 mov [pkLastBlockedProj],0
 mov [pkLastBlockedFile],0
 mov byte [packImportHashA],0
 mov [packTab],2
 stdcall StartTransition
 stdcall SyncPage
 mov [packUiResult],0
 mov [packUiAction],5
 stdcall StartWorker,PackWorker
.done:
 ret
endp

; A preview is immutable until another archive is selected. Merely inspecting
; it neither creates an instance nor changes the current game directory.
proc PackImportPreview uses ebx
 cmp [packInspectReady],1
 jne .bad
 mov eax,[packInspectFormat]
 cmp eax,1
 jb .bad
 cmp eax,4
 ja .bad
 mov [packImportFormat],eax
 mov eax,[packInspectFiles]
 sub eax,[pkEmbeddedCount]
 cinvoke wsprintfW,packImportCountsW,sPackImportCounts,eax,[pkEmbeddedCount]
 invoke MultiByteToWideChar,65001,8,packInspectName,-1,packImportNameW,256
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,8,packInspectBase,-1,packImportVersionW,384
 test eax,eax
 jz .bad
 mov ebx,[packInspectLoaderKind]
 cmp ebx,4
 ja .bad
 cmp ebx,0
 je .identity
 invoke lstrcatW,packImportVersionW,packPreviewSeparator
 invoke lstrcatW,packImportVersionW,dword [vUiNames+ebx*4]
 invoke MultiByteToWideChar,65001,8,packInspectLoader,-1,packUiWide,2048
 test eax,eax
 jz .bad
 invoke lstrlenW,packImportVersionW
 mov ebx,eax
 invoke lstrlenW,packUiWide
 add eax,ebx
 cmp eax,382
 jae .bad
 invoke lstrcatW,packImportVersionW,packPreviewSpace
 invoke lstrcatW,packImportVersionW,packUiWide
.identity:
 invoke lstrlenA,packInspectHash
 cmp eax,40
 jne .bad
 invoke lstrcpyA,packImportHashA,packInspectHash
 stdcall PackSuggestImportFolder
 invoke SetWindowTextW,[hPackImportFolder],packImportFolderW
 mov [packImportReady],1
 mov eax,1
 ret
.bad:
 mov [packImportReady],0
 xor eax,eax
 ret
endp

proc PackImportLeafSafe uses esi,nameW
 mov esi,[nameW]
 cmp word [esi],'.'               ; installed scan omits dot-prefixed names
 je .bad
 stdcall VsValidText,esi,80
 test eax,eax
 jz .bad
 invoke lstrlenW,esi
 stdcall PkComponentSafe,esi,eax
 test eax,eax
 jz .bad
 ; PkComponentSafe expects its caller to split forward slashes.
.next:
 lodsw
 cmp ax,'/'
 je .bad
 test ax,ax
 jnz .next
 sub esi,2                       ; reserve names ending in the worker's stage suffix
 invoke lstrlenW,pkStageSuffix
 shl eax,1
 sub esi,eax
 cmp esi,[nameW]
 jb .good
 invoke lstrcmpiW,esi,pkStageSuffix
 test eax,eax
 jz .bad
.good:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; After leaf validation, report available (1), occupied (-1), or inaccessible (0).
proc PackImportFolderState uses ebx
 invoke lstrlenW,packRoot
 mov ebx,eax
 invoke lstrlenW,packImportFolderW
 lea eax,[eax+ebx+1]
 cmp eax,850                      ; same maximum as PkPrepareStage
 ja .bad
 invoke lstrcpyW,packDestination,packRoot
 invoke lstrcatW,packDestination,packBackslash
 invoke lstrcatW,packDestination,packImportFolderW
 invoke GetFileAttributesW,packDestination
 cmp eax,-1
 jne .occupied
 invoke GetLastError
 cmp eax,2
 je .stage
 cmp eax,3
 je .free                          ; instances/ is created by the worker
 jmp .bad
.stage:
 invoke lstrcpyW,packUiWide2,packDestination
 invoke lstrcatW,packUiWide2,pkStageSuffix
 invoke GetFileAttributesW,packUiWide2
 cmp eax,-1
 je .missing
 stdcall PackStageMatches,packUiWide2,packImportHashA
 test eax,eax
 jz .occupied
 ret
.missing:
 invoke GetLastError
 cmp eax,2
 je .free
 cmp eax,3
 jne .bad
.free:
 mov eax,1
 ret
.occupied:
 mov eax,-1
 ret
.bad:
 xor eax,eax
 ret
endp

proc PackSuggestImportFolder uses ebx esi edi
 ; Copy packImportNameW and sanitize trailing slashes/spaces/dots & invalid chars
 ; (e.g. "TerraFirmaGreg-Modern\" -> "TerraFirmaGreg-Modern").
 invoke lstrcpyW,packUiIdentity,packImportNameW
 mov esi,packUiIdentity
 mov edi,packUiIdentity
.cleanLoop:
 mov ax,[esi]
 test ax,ax
 jz .trimEnd
 cmp ax,'\'
 je .skipInvalid
 cmp ax,'/'
 je .skipInvalid
 cmp ax,':'
 je .replaceSpace
 cmp ax,'*'
 je .skipInvalid
 cmp ax,'?'
 je .skipInvalid
 cmp ax,'"'
 je .skipInvalid
 cmp ax,'<'
 je .skipInvalid
 cmp ax,'>'
 je .skipInvalid
 cmp ax,'|'
 je .skipInvalid
 mov [edi],ax
 add edi,2
 jmp .nextChar
.replaceSpace:
 mov word [edi],' '
 add edi,2
.skipInvalid:
.nextChar:
 add esi,2
 jmp .cleanLoop
.trimEnd:
 mov word [edi],0
.trimLoop:
 cmp edi,packUiIdentity
 jbe .validateClean
 sub edi,2
 mov ax,[edi]
 cmp ax,' '
 je .cutTail
 cmp ax,'.'
 je .cutTail
 jmp .validateClean
.cutTail:
 mov word [edi],0
 jmp .trimLoop
.validateClean:
 cmp word [packUiIdentity],0
 je .fallback
 stdcall PackImportLeafSafe,packUiIdentity
 test eax,eax
 jz .fallback
 invoke lstrlenW,packUiIdentity
 cmp eax,72                       ; allow room for numbered duplicates
 ja .fallback
 jmp .choose
.fallback:
 ; A digest-based ASCII name also resumes if the manifest name is unusable.
 invoke lstrcpyW,packUiIdentity,packImportPrefix
 invoke MultiByteToWideChar,65001,0,packImportHashA,8,packUiWide,8
 mov word [packUiWide+16],0
 invoke lstrcatW,packUiIdentity,packUiWide
.choose:
 invoke lstrcpyW,packImportFolderW,packUiIdentity
 mov ebx,1
.try:
 stdcall PackImportFolderState
 cmp eax,-1
 jne .done
 inc ebx
 cmp ebx,1000
 ja .done
 cinvoke wsprintfW,packImportFolderW,packImportNumbered,packUiIdentity,ebx
 jmp .try
.done:
 ret
endp

proc PackOpenExtraModsDir
 cmp word [packExtraModsRoot],0
 je .done
 stdcall EnsureDirectory,packExtraModsRoot
 invoke ShellExecuteW,[hWnd],openVerb,packExtraModsRoot,0,0,SW_SHOWNORMAL
.done:
 ret
endp

proc PackOpenBlockedCfPage uses ebx esi edi
 ; Prism Launcher style: open official download web pages for all collected blocked mods
 ; (capped at 12 browser tabs per click with brief spacing so browsers don't drop tabs).
 mov ebx,[pkBlockedCount]
 test ebx,ebx
 jz .singleFallback
 cmp ebx,PK_BLOCKED_MAX
 jbe @f
 mov ebx,PK_BLOCKED_MAX
@@:
 cmp ebx,12
 jbe @f
 mov ebx,12
@@:
 xor esi,esi
.openLoop:
 cmp esi,ebx
 jae .done
 imul edi,esi,PK_B_SIZE
 add edi,pkBlockedItems
 cmp byte [edi+PK_B_URL],0
 je .nextTab
 lea eax,[edi+PK_B_URL]
 invoke MultiByteToWideChar,65001,0,eax,-1,packUiWide,2048
 test eax,eax
 jz .nextTab
 invoke ShellExecuteW,[hWnd],openVerb,packUiWide,0,0,SW_SHOWNORMAL
 inc esi
 cmp esi,ebx
 jae .done
 invoke Sleep,120
 jmp .openLoop
.nextTab:
 inc esi
 jmp .openLoop
.singleFallback:
 cmp [pkLastBlockedProj],0
 je .done
 cmp [pkLastBlockedFile],0
 je .projOnly
 cinvoke wsprintfW,packUiWide,packCfFileUrlFmt,[pkLastBlockedProj],[pkLastBlockedFile]
 jmp .openOne
.projOnly:
 cinvoke wsprintfW,packUiWide,packCfProjUrlFmt,[pkLastBlockedProj]
.openOne:
 invoke ShellExecuteW,[hWnd],openVerb,packUiWide,0,0,SW_SHOWNORMAL
.done:
 ret
endp

; Prism Launcher style workflow when modpack import finishes downloadable mods and has
; blocked/un-downloadable mods left: auto-open download pages and offer Continue / Skip / Cancel.
proc PackHandleBlockedMods uses ebx esi edi,action
 local shown:DWORD
 stdcall PackOpenBlockedCfPage
 mov word [packBlockedListW],0
 mov ebx,[pkBlockedCount]
 cmp ebx,PK_BLOCKED_MAX
 jbe @f
 mov ebx,PK_BLOCKED_MAX
@@:
 mov [shown],ebx
 cmp [shown],10
 jbe @f
 mov [shown],10
@@:
 xor esi,esi
.listLoop:
 cmp esi,[shown]
 jae .chkMore
 imul edi,esi,PK_B_SIZE
 add edi,pkBlockedItems
 lea eax,[edi+PK_B_NAME]
 invoke MultiByteToWideChar,65001,0,eax,-1,packUiWide2,256
 test eax,eax
 jz .nextItem
 cinvoke wsprintfW,packBlockedLineW,packBulletFmtW,packUiWide2
 invoke lstrlenW,packBlockedListW
 mov edx,eax
 invoke lstrlenW,packBlockedLineW
 add eax,edx
 cmp eax,1960
 jae .chkMore
 invoke lstrcatW,packBlockedListW,packBlockedLineW
.nextItem:
 inc esi
 jmp .listLoop
.chkMore:
 mov eax,[pkBlockedCount]
 cmp eax,[shown]
 jbe .ask
 sub eax,[shown]
 cinvoke wsprintfW,packBlockedLineW,packMoreFmtW,eax
 invoke lstrcatW,packBlockedListW,packBlockedLineW
.ask:
 cinvoke wsprintfW,packBlockedPromptW,sPackBlockedPrompt,[pkBlockedCount],packBlockedListW
 invoke MessageBoxW,[hWnd],packBlockedPromptW,sPackBlockedTitle,MB_YESNOCANCEL+MB_ICONINFORMATION
 cmp eax,IDYES
 je .retry
 cmp eax,IDNO
 je .skipAndRetry
 ret
.skipAndRetry:
 cmp [pkSkipMissing],0
 jne .retry
 mov [packTempSkip],1
 mov [pkSkipMissing],1
.retry:
 mov eax,[action]
 mov [packUiAction],eax
 mov [packUiResult],0
 stdcall StartWorker,PackWorker
 ret
endp

proc PackOpenLocalModsDir
 invoke SendMessageW,[hPackLocal],LB_GETCURSEL,0,0
 cmp eax,[packLocalCount]
 jae .done
 shl eax,11
 add eax,packLocalDirs
 invoke lstrcpyW,packUiWide,eax
 invoke lstrcatW,packUiWide,packModsSubW
 stdcall EnsureDirectory,packUiWide
 invoke ShellExecuteW,[hWnd],openVerb,packUiWide,0,0,SW_SHOWNORMAL
.done:
 ret
endp

proc PackImportDestination
 cmp [packImportReady],1
 jne .bad
 invoke GetWindowTextW,[hPackImportFolder],packImportFolderW,128
 stdcall PackImportLeafSafe,packImportFolderW
 test eax,eax
 jz .bad
 stdcall PackImportFolderState
 cmp eax,1
 jne .bad
 ret
.bad:
 xor eax,eax
 ret
endp

proc PackImportStart
 cmp [busy],0
 jne .done
 stdcall PackImportDestination
 test eax,eax
 jz .invalid
 mov [packUiResult],0
 mov [packUiAction],4
 stdcall StartWorker,PackWorker
 ret
.invalid:
 invoke lstrcpyW,statusText,sPackImportInvalidFolder
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp

proc PackImportClear
 cmp [busy],0
 jne .done
 mov [packImportReady],0
 mov [pkBlockedCount],0
 mov [pkLastBlockedProj],0
 mov [pkLastBlockedFile],0
 mov byte [packImportHashA],0
 mov word [packImportArchiveW],0
 mov word [packImportNameW],0
 mov word [packImportVersionW],0
 invoke SetWindowTextW,[hPackImportFolder],emptyW
 invoke lstrcpyW,statusText,sReady
 stdcall SyncPage
.done:
 ret
endp

proc PackWorker,param
 mov [packUiResult],0
 cmp [packUiAction],1
 je .search
 cmp [packUiAction],2
 je .versions
 cmp [packUiAction],5
 je .inspect
 cmp [packUiAction],6
 je .exportPreview
 cmp [packUiAction],7
 je .exportBuild
 cmp [packUiAction],8
 je .liScan
 cmp [packUiAction],9
 je .liImport
 cmp [packUiAction],10
 je .deletePerm
 cmp [packUiAction],11
 je .deleteTrash
 cmp [packUiAction],4
 je .install
 cmp [packUiAction],3
 jne .finish
 stdcall PackDownload,[packSelectedFile],packArchive
 test eax,eax
 jz .finish
.install:
 stdcall EnsureDirectory,packRoot
 test eax,eax
 jnz .readyInstall
 stdcall SetStatusA,pkMsgDestination
 jmp .finish
.readyInstall:
 cmp [packUiAction],4
 jne .downloadInstall
 stdcall PackInstallChecked,packImportArchiveW,packDestination,packImportHashA
 jmp .installed
.downloadInstall:
 stdcall PackInstall,packArchive,packDestination
.installed:
 mov [packUiResult],eax
 jmp .finish
.inspect:
 stdcall PackInspect,packImportArchiveW
 mov [packUiResult],eax
 jmp .finish
.exportPreview:
 stdcall PackExportInspect,peUiRootW,peUiVersionA,[peUiSaves]
 mov [packUiResult],eax
 jmp .finish
.exportBuild:
 stdcall PackExportBuild
 mov [packUiResult],eax
 jmp .finish
.liScan:
 stdcall LiScanRoot,liUiRootW
 mov [packUiResult],eax
 jmp .finish
.liImport:
 stdcall LiImportIndex,[liUiSelIdx],liUiFolderW
 mov [packUiResult],eax
 jmp .finish
.deletePerm:
 stdcall SetStatusA,packMsgDeleting
 stdcall PackDeletePermanent,packRoot,packDeleteLeafW
 mov [packUiResult],eax
 jmp .finish
.deleteTrash:
 stdcall SetStatusA,packMsgDeleting
 stdcall PackTrash,packRoot,packDeleteLeafW
 mov [packUiResult],eax
 jmp .finish
.search:
 stdcall PackSearch
 jmp .finish
.versions:
 stdcall PackVersions
.finish:
 invoke PostMessageW,[hWnd],WM_FINISHED,0,0
 ret
endp
proc PackFinishUI uses ebx esi
 cmp [packTempSkip],0
 je .chkAct
 mov [packTempSkip],0
 mov [pkSkipMissing],0
.chkAct:
 cmp [packUiAction],0
 je .done
 cmp [packUiAction],1
 je .projects
 cmp [packUiAction],2
 je .files
 cmp [packUiAction],5
 je .preview
 cmp [packUiAction],10
 jae .deleteFinish
 cmp [packUiAction],8
 jae .liFinish
 cmp [packUiAction],6
 jae .export
 cmp [packUiResult],1
 jne .installFailed
 cmp [packUiAction],4
 jne .installed
 mov [packImportReady],0
 mov [pkBlockedCount],0
 mov [pkLastBlockedProj],0
 mov [pkLastBlockedFile],0
 mov byte [packImportHashA],0
.installed:
 mov [packTab],1
 stdcall PackScanLocal
 stdcall SyncPage
 jmp .reset
.installFailed:
 cmp [engineCancel],0
 jne .reset
 cmp [modCancel],0
 jne .reset
 cmp [pkBlockedCount],0
 je .reset
 mov ebx,[packUiAction]
 mov [packUiAction],0
 stdcall PackHandleBlockedMods,ebx
 ret
.preview:
 mov [packImportReady],0
 cmp [packUiResult],1
 jne .previewShown
 stdcall PackImportPreview
 test eax,eax
 jz .previewShown
 invoke lstrcpyW,statusText,sPackImportReady
.previewShown:
 cmp [currentPage],5
 jne .reset
 stdcall SyncPage
 jmp .reset
.export:
 stdcall PackExportUiFinish
 jmp .reset
.liFinish:
 stdcall LiUiFinish
 jmp .reset
.deleteFinish:
 stdcall PackDeleteFinish
 jmp .reset
.projects:
 invoke SendMessageW,[hPackProjects],LB_RESETCONTENT,0,0
 xor esi,esi
.projectLoop:
 cmp esi,[packProjectCount]
 jae .reset
 imul ebx,esi,MP_SIZE
 add ebx,packProjects+MP_TITLE
 invoke MultiByteToWideChar,65001,0,ebx,-1,packUiWide,2048
 invoke SendMessageW,[hPackProjects],LB_ADDSTRING,0,packUiWide
 inc esi
 jmp .projectLoop
.files:
 invoke SendMessageW,[hPackFiles],LB_RESETCONTENT,0,0
 xor esi,esi
.fileLoop:
 cmp esi,[packFileCount]
 jae .select
 imul ebx,esi,MF_SIZE
 add ebx,packFiles+MF_TITLE
 invoke MultiByteToWideChar,65001,0,ebx,-1,packUiWide,2048
 invoke SendMessageW,[hPackFiles],LB_ADDSTRING,0,packUiWide
 inc esi
 jmp .fileLoop
.select:
 cmp [packFileCount],0
 je .reset
 mov [packSelectedFile],0
 invoke SendMessageW,[hPackFiles],LB_SETCURSEL,0,0
.reset:
 mov [packUiAction],0
.done:
 ret
endp
; Resolve the best launchable version inside packDirW:
; Always prefers a standalone modloader profile (Forge/Fabric/NeoForge/Quilt) over an orphan
; vanilla profile even if .offset-pack.json still references the vanilla version ID.
proc PackResolveBestVersion uses ebx esi edi,packDirW,curVerA,outVerA
 locals
  find WIN32_FIND_DATAW
  pat rw 1024
  candA rb 128
  fallbackA rb 128
  rec rb VS_SIZE
  fh dd ?
  hasFallback dd ?
 endl
 mov [fh],-1
 mov [hasFallback],0
 mov byte [fallbackA],0
 cmp [curVerA],0
 je .scanAll
 mov esi,[curVerA]
 cmp byte [esi],0
 je .scanAll
 stdcall VsRead,[packDirW],esi,addr rec,1
 test eax,eax
 jz .scanAll
 cmp dword [rec+VS_LOADER],0
 je .saveCurVanilla
 invoke lstrcpyA,[outVerA],esi
 mov eax,1
 ret
.saveCurVanilla:
 invoke lstrcpyA,addr fallbackA,esi
 mov [hasFallback],1
.scanAll:
 invoke lstrlenW,[packDirW]
 cmp eax,950
 ja .useFallback
 invoke lstrcpyW,addr pat,[packDirW]
 invoke lstrcatW,addr pat,eVersions
 invoke lstrcatW,addr pat,eGlob
 invoke FindFirstFileW,addr pat,addr find
 cmp eax,-1
 je .useFallback
 mov [fh],eax
.loop:
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .next
 cmp word [find.cFileName],'.'
 je .next
 invoke WideCharToMultiByte,65001,0,addr find.cFileName,-1,addr candA,128,0,0
 test eax,eax
 jz .next
 stdcall VersionsSafeId,addr candA
 test eax,eax
 jz .next
 stdcall VsRead,[packDirW],addr candA,addr rec,1
 test eax,eax
 jz .next
 cmp dword [rec+VS_LOADER],0
 je .chkFallback
 invoke FindClose,[fh]
 invoke lstrcpyA,[outVerA],addr candA
 mov eax,1
 ret
.chkFallback:
 cmp [hasFallback],0
 jne .next
 invoke lstrcpyA,addr fallbackA,addr candA
 mov [hasFallback],1
.next:
 invoke FindNextFileW,[fh],addr find
 test eax,eax
 jnz .loop
 invoke FindClose,[fh]
.useFallback:
 cmp [hasFallback],0
 je .none
 invoke lstrcpyA,[outVerA],addr fallbackA
 mov eax,1
 ret
.none:
 xor eax,eax
 ret
endp

proc PackScanLocal uses ebx esi edi
 locals
  find dd ?
  response dd ?
  ctx dd ?
  root dd ?
  textLength dd ?
  verW rw 128
  rowW rw 512
  modCnt dd ?
 endl
 mov [packLocalCount],0
 invoke SendMessageW,[hPackLocal],LB_RESETCONTENT,0,0
 cmp word [packRoot],0
 je .done
 stdcall PackUiDirectory,packRoot
 test eax,eax
 jz .done
 invoke lstrcpyW,packUiWide,packRoot
 invoke lstrcatW,packUiWide,packWildcard
 invoke FindFirstFileW,packUiWide,packFind
 cmp eax,-1
 je .done
 mov [find],eax
.next:
 test [packFind.dwFileAttributes],400h
 jnz .advance
 test [packFind.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .advance
 cmp word [packFind.cFileName],'.'
 je .advance
 cmp [packLocalCount],128
 jae .close
 ; Every stored directory must fit gameDir's 1024 UTF-16 units.
 invoke lstrlenW,packRoot
 mov esi,eax
 invoke lstrlenW,packFind.cFileName
 add eax,esi
 inc eax
 cmp eax,1024
 jae .advance
 mov ebx,[packLocalCount]
 imul ebx,2048
 add ebx,packLocalDirs
 invoke lstrcpyW,ebx,packRoot
 invoke lstrcatW,ebx,packBackslash
 invoke lstrcatW,ebx,packFind.cFileName
 invoke lstrcpyW,packUiWide,ebx
 invoke lstrcatW,packUiWide,packMarkerSuffix
 stdcall PackUiRegularFile,packUiWide
 test eax,eax
 jz .advance
 stdcall EReadFile,packUiWide
 test eax,eax
 jz .advance
 mov [response],eax
 stdcall JsonParse,eax
 mov [ctx],eax
 test eax,eax
 jz .freeResponse
 stdcall JsonRoot,eax
 mov [root],eax
 stdcall JsonGet,[ctx],eax,packKeyComplete
 stdcall JsonBool,[ctx],eax
 cmp eax,1
 jne .freeContext
 stdcall JsonGet,[ctx],[root],packKeyVersion
 mov esi,[packLocalCount]
 shl esi,7
 add esi,packLocalVersions
 stdcall JsonString,[ctx],eax,esi,128
 test eax,eax
 jz .freeContext
 cmp eax,128
 jae .freeContext
 mov [textLength],eax
 invoke lstrlenA,esi
 cmp eax,[textLength]
 jne .freeContext
 stdcall VersionsSafeId,esi
 test eax,eax
 jnz .resolveVer
 mov byte [esi],0
.resolveVer:
 ; Upgrade vanilla/stale marker version to the pack's real modloader version if present.
 stdcall PackResolveBestVersion,ebx,esi,esi
 test eax,eax
 jz .freeContext
 stdcall PackUiVersionDir,ebx,esi
 test eax,eax
 jz .freeContext
 stdcall JsonGet,[ctx],[root],packKeyName
 stdcall JsonString,[ctx],eax,packUiNameA,1024
 test eax,eax
 jz .freeContext
 cmp eax,1024
 jae .freeContext
 mov [textLength],eax
 invoke lstrlenA,packUiNameA
 cmp eax,[textLength]
 jne .freeContext
 mov edi,[packLocalCount]
 shl edi,9
 add edi,packLocalNames
 invoke MultiByteToWideChar,65001,8,packUiNameA,-1,edi,256
 test eax,eax
 jz .freeContext
 invoke MultiByteToWideChar,65001,0,esi,-1,addr verW,128
 stdcall LiCountMods,ebx
 mov [modCnt],eax
 cinvoke wsprintfW,addr rowW,sPackLocalRowFmt,edi,addr verW,[modCnt],packFind.cFileName
 invoke SendMessageW,[hPackLocal],LB_ADDSTRING,0,addr rowW
 inc [packLocalCount]
.freeContext:
 stdcall JsonFree,[ctx]
.freeResponse:
 stdcall FreeMem,[response]
.advance:
 invoke FindNextFileW,[find],packFind
 test eax,eax
 jnz .next
.close:
 invoke FindClose,[find]
 ; Auto-select the most recently imported pack (pkDestination), else currently active gameDir, else index 0.
 cmp [packLocalCount],0
 je .done
 xor ebx,ebx
 mov edi,pkDestination
 cmp word [edi],0
 jne .tryFindTarget
 mov edi,gameDir
 cmp word [edi],0
 je .selRow
.tryFindTarget:
 xor esi,esi
.findDest:
 cmp esi,[packLocalCount]
 jae .selRow
 mov eax,esi
 imul eax,2048
 add eax,packLocalDirs
 invoke lstrcmpiW,eax,edi
 test eax,eax
 jnz .nextDest
 mov ebx,esi
 jmp .selRow
.nextDest:
 inc esi
 jmp .findDest
.selRow:
 invoke SendMessageW,[hPackLocal],LB_SETCURSEL,ebx,0
.done:
 ret
endp
; Local markers and profiles are data, never authority to follow reparse points.
proc PackUiDirectory,path
 invoke GetFileAttributesW,[path]
 cmp eax,-1
 je .bad
 test eax,400h
 jnz .bad
 test eax,FILE_ATTRIBUTE_DIRECTORY
 jz .bad
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp
proc PackUiRegularFile,path
 invoke GetFileAttributesW,[path]
 cmp eax,-1
 je .bad
 test eax,400h or FILE_ATTRIBUTE_DIRECTORY
 jnz .bad
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp
; On success, packUiWide holds versions/<id> and packUiWide2 its leaf.
; Check again on activation in case the version changed since the list scan.
proc PackUiVersionDir,rootW,idA
 stdcall PackUiDirectory,[rootW]
 test eax,eax
 jz .done
 invoke lstrcpyW,packUiWide,[rootW]
 invoke lstrcatW,packUiWide,eVersions
 stdcall PackUiDirectory,packUiWide
 test eax,eax
 jz .done
 invoke MultiByteToWideChar,65001,8,[idA],-1,packUiWide2,2048
 test eax,eax
 jz .done
 invoke lstrcatW,packUiWide,packUiWide2
 stdcall PackUiDirectory,packUiWide
.done:
 ret
endp

proc PackActivateSelected uses ebx esi edi
 locals
  verW rw 128
  iniW rw 1536
  isoModsW rw 1536
 endl
 cmp [busy],0
 jne .done
 cmp [packLocalCount],0
 je .fail
 invoke SendMessageW,[hPackLocal],LB_GETCURSEL,0,0
 cmp eax,[packLocalCount]
 jb .haveSel
 xor eax,eax
 invoke SendMessageW,[hPackLocal],LB_SETCURSEL,0,0
.haveSel:
 mov ebx,eax
 shl eax,11
 add eax,packLocalDirs
 mov esi,eax
 mov eax,ebx
 shl eax,7
 add eax,packLocalVersions
 mov edi,eax
 ; Re-resolve to ensure a modloader version is always preferred over an orphan vanilla profile.
 stdcall PackResolveBestVersion,esi,edi,edi
 test eax,eax
 jz .fail
 stdcall PackUiVersionDir,esi,edi
 test eax,eax
 jz .fail
 invoke lstrcatW,packUiWide,packBackslash
 invoke lstrcatW,packUiWide,packUiWide2
 invoke lstrcatW,packUiWide,eJsonExt
 stdcall PackUiRegularFile,packUiWide
 test eax,eax
 jz .fail
 stdcall EStandaloneProfile,packUiWide
 test eax,eax
 jz .fail
 invoke lstrlenW,packUiWide
 mov word [packUiWide+eax*2-10],'.'
 mov word [packUiWide+eax*2-8],'j'
 mov word [packUiWide+eax*2-6],'a'
 mov word [packUiWide+eax*2-4],'r'
 mov word [packUiWide+eax*2-2],0
 stdcall PackUiRegularFile,packUiWide
 test eax,eax
 jz .fail
 ; Guard: if the pack has mods in <packDir>\mods\ while .offset-profile.ini has Isolate=1
 ; pointing at an empty versions\<ver>\game\mods\, clear Isolate=0 so mods load on launch!
 stdcall LiSubDirHasFiles,esi,liModsSubW
 test eax,eax
 jz .applyPack
 invoke MultiByteToWideChar,65001,8,edi,-1,addr verW,128
 test eax,eax
 jz .applyPack
 invoke lstrcpyW,addr iniW,esi
 invoke lstrcatW,addr iniW,eVersions
 invoke lstrcatW,addr iniW,addr verW
 invoke lstrcpyW,addr isoModsW,addr iniW
 invoke lstrcatW,addr iniW,vsIniSuffix
 invoke GetPrivateProfileIntW,vsSection,vsKeyIsolate,0,addr iniW
 cmp eax,1
 jne .applyPack
 invoke lstrcatW,addr isoModsW,vsGameSuffix
 stdcall LiSubDirHasFiles,addr isoModsW,liModsSubW
 test eax,eax
 jnz .applyPack
 invoke WritePrivateProfileStringW,vsSection,vsKeyIsolate,vsZero,addr iniW
.applyPack:
 invoke lstrcpyW,gameDir,esi
 invoke SetWindowTextW,[hGameDir],gameDir
 invoke lstrcpyA,selectedVersion,edi
 mov [muCheckedCount],0
 mov [vmActive],0
 stdcall EngineScanVersions,[hVersion]
 stdcall ShowHomeVersion
 stdcall RefreshHomeVersionSettings
 stdcall ModSyncSelectedProfile
 stdcall SaveSettings
 test eax,eax
 jnz .goHome
 ; Even if another draft setting failed SaveSettings, persist GameDirectory & Version
 ; and switch cleanly to the selected modpack!
 stdcall EnsureSettingsIni
 invoke WritePrivateProfileStringW,sectionName,kGame,gameDir,iniPath
 invoke MultiByteToWideChar,65001,0,selectedVersion,-1,addr verW,128
 invoke WritePrivateProfileStringW,sectionName,kVersion,addr verW,iniPath
.goHome:
 stdcall GoPage,0
 ret
.fail:
 invoke lstrcpyW,statusText,sPackActivateFailed
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp

proc PackDeleteSelected uses ebx esi edi
 locals
  prompt rw 1024
 endl
 cmp [busy],0
 jne .done
 cmp [packLocalCount],0
 je .noSel
 invoke SendMessageW,[hPackLocal],LB_GETCURSEL,0,0
 cmp eax,[packLocalCount]
 jae .noSel
 mov ebx,eax
 shl eax,11
 add eax,packLocalDirs
 invoke lstrcpyW,packDeleteDirW,eax
 mov eax,ebx
 shl eax,9
 add eax,packLocalNames
 invoke lstrcpyW,packDeleteNameW,eax
 ; Extract leaf folder name after last '\'
 mov esi,packDeleteDirW
 mov edi,esi
.findLeaf:
 lodsw
 test ax,ax
 jz .leafReady
 cmp ax,92
 jne .findLeaf
 mov edi,esi
 jmp .findLeaf
.leafReady:
 invoke lstrlenW,edi
 test eax,eax
 jz .failed
 cmp eax,255
 ja .failed
 invoke lstrcpyW,packDeleteLeafW,edi
 cinvoke wsprintfW,addr prompt,sPackDeleteConfirm,packDeleteNameW
 invoke MessageBoxW,[hWnd],addr prompt,sPackDelete,MB_YESNOCANCEL+MB_ICONWARNING+MB_DEFBUTTON3
 cmp eax,IDYES
 je .doPerm
 cmp eax,IDNO
 jne .done
 mov [packDeletePerm],0
 mov [packUiResult],0
 mov [packUiAction],11
 stdcall StartWorker,PackWorker
 ret
.doPerm:
 mov [packDeletePerm],1
 mov [packUiResult],0
 mov [packUiAction],10
 stdcall StartWorker,PackWorker
 ret
.noSel:
 invoke lstrcpyW,statusText,sPackDeleteSelect
 invoke InvalidateRect,[hWnd],0,0
 ret
.failed:
 invoke lstrcpyW,statusText,sPackDeleteFailed
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp

proc PackDeleteFinish uses ebx esi edi
 locals
  canonDel rw 1024
  canonCur rw 1024
  savedRoot rw 1024
  canonSaved rw 1024
  defDir rw 1024
  verW rw 128
  switched dd ?
 endl
 cmp [packUiResult],1
 jne .failed
 mov [switched],0
 ; Clear pkDestination if it pointed at the deleted modpack
 cmp word [pkDestination],0
 je .canon
 invoke lstrcmpiW,pkDestination,packDeleteDirW
 test eax,eax
 jnz .canon
 mov word [pkDestination],0
.canon:
 stdcall CanonicalGameRoot,packDeleteDirW,addr canonDel
 test eax,eax
 jz .rescan
 ; Build default .minecraft path beside OFFSET.exe for safe active-instance fallback
 invoke GetModuleFileNameW,0,addr defDir,1024
 lea esi,[defDir]
 mov edi,esi
.walkExe:
 mov ax,[esi]
 test ax,ax
 jz .cutExe
 cmp ax,92
 jne @f
 mov edi,esi
@@:
 add esi,2
 jmp .walkExe
.cutExe:
 mov word [edi],0
 invoke lstrcatW,addr defDir,eMinecraft
 ; If currently active gameDir is the deleted pack, switch back to default .minecraft
 stdcall CanonicalGameRoot,gameDir,addr canonCur
 test eax,eax
 jz .chkIni
 invoke lstrcmpiW,addr canonCur,addr canonDel
 test eax,eax
 jnz .chkIni
 invoke lstrcpyW,gameDir,addr defDir
 stdcall EnsureDirectory,gameDir
 invoke SetWindowTextW,[hGameDir],gameDir
 stdcall EngineScanVersions,[hVersion]
 mov word [verW],0
 invoke SendMessageW,[hVersion],CB_GETLBTEXT,0,addr verW
 cmp eax,CB_ERR
 jne .haveVer
 mov word [verW],0
.haveVer:
 stdcall HomeVersionFromWide,addr verW
 stdcall ShowHomeVersion
 mov [muCheckedCount],0
 stdcall RefreshHomeVersionSettings
 stdcall ModSyncSelectedProfile
 stdcall SaveSettings
 mov [switched],1
.chkIni:
 ; Also ensure offset.ini does not keep pointing to the deleted modpack
 invoke GetPrivateProfileStringW,sectionName,kGame,emptyW,addr savedRoot,1024,iniPath
 cmp word [savedRoot],0
 je .rescan
 stdcall CanonicalGameRoot,addr savedRoot,addr canonSaved
 test eax,eax
 jz .rescan
 invoke lstrcmpiW,addr canonSaved,addr canonDel
 test eax,eax
 jnz .rescan
 stdcall EnsureSettingsIni
 invoke WritePrivateProfileStringW,sectionName,kGame,addr defDir,iniPath
 cmp [switched],0
 jne .rescan
 invoke WritePrivateProfileStringW,sectionName,kVersion,emptyW,iniPath
.rescan:
 stdcall PackScanLocal
 stdcall SyncPage
 mov eax,sPackTrashed
 cmp [packDeletePerm],0
 je @f
 mov eax,sPackDeleted
@@:
 invoke lstrcpyW,statusText,eax
 invoke InvalidateRect,[hWnd],0,0
 ret
.failed:
 invoke lstrcpyW,statusText,sPackDeleteFailed
 invoke InvalidateRect,[hWnd],0,0
 ret
endp
proc PackCommand,wparam
 stdcall PackExportUiCommand,[wparam]
 stdcall LiUiCommand,[wparam]
 cmp [currentPage],5
 jne .done
 cmp [busy],0
 jne .done
 mov eax,[wparam]
 mov edx,eax
 shr edx,16
 and eax,0FFFFh
 cmp eax,403
 je .loaderChange
 cmp eax,404
 je .project
 cmp eax,405
 je .file
 ret
.loaderChange:
 cmp edx,CBN_SELCHANGE
 jne .done
 mov [packOffset],0
 stdcall PackBeginSearch
 ret
.project:
 cmp edx,LBN_SELCHANGE
 jne .done
 invoke SendMessageW,[hPackProjects],LB_GETCURSEL,0,0
 cmp eax,[packProjectCount]
 jae .done
 mov [packSelectedProject],eax
 mov [packSelectedFile],-1
 mov [packFileCount],0
 invoke SendMessageW,[hPackFiles],LB_RESETCONTENT,0,0
 mov [packUiResult],0
 mov [packUiAction],2
 stdcall StartWorker,PackWorker
 ret
.file:
 cmp edx,LBN_SELCHANGE
 jne .done
 invoke SendMessageW,[hPackFiles],LB_GETCURSEL,0,0
 mov [packSelectedFile],eax
.done:
 ret
endp
proc PaintPacks,dc
 cmp [detailActive],0
 je .browser
 stdcall PaintProjectDetail,[dc]
 ret
.browser:
 stdcall PageHeader,eyebrowPacks,sPacks,6
 mov [segLabels],sPackBrowse
 mov [segLabels+4],sVInstalledTab
 mov [segLabels+8],sPackImportTab
 mov [segLabels+12],sPackFullImportTab
 mov [segLabels+16],sPackExportTab
 stdcall Segmented,252,124,640,42,5,2,segLabels,[packTab],[fBody]
 mov eax,sPackImport
 cmp [packTab],4
 jne @f
 mov eax,sPackExportChoose
 jmp .topButton
@@:
 cmp [packTab],3
 jne @f
 mov eax,sLiBrowseRoot
 jmp .topButton
@@:
 cmp [packTab],2
 jne @f
 mov eax,sPackChooseArchive
@@:
.topButton:
 cmp [busy],0
 je @f
 cmp [workerCallback],PackWorker
 jne @f
 mov eax,sModCancel
@@:
 stdcall Button,[dc],eax,916,124,172,42,0
 cmp [packTab],4
 je .export
 cmp [packTab],3
 je .fullImport
 cmp [packTab],2
 je .import
 cmp [packTab],0
 jne .local
 stdcall Card,252,185,836,84,18
 stdcall Text,[dc],sModKeyword,280,190,340,18,[fSmall],C_MUTED
 stdcall Text,[dc],sPackGameCue,656,190,120,18,[fSmall],C_MUTED
 stdcall Text,[dc],sModLoader,788,190,126,18,[fSmall],C_MUTED
 stdcall Field,278,209,366,40,[hPackQuery]
 stdcall Field,654,209,122,40,[hPackGame]
 mov eax,sModSearch
 cmp [busy],0
 je @f
 cmp [workerCallback],PackWorker
 jne @f
 mov eax,sModCancel
@@:
 stdcall Button,[dc],eax,926,208,138,42,1
 stdcall Card,252,285,418,320,18
 stdcall Card,686,285,402,320,18
 stdcall Button,[dc],sModPrev,252,616,88,40,0
 stdcall Button,[dc],sModNext,350,616,88,40,0
 stdcall Button,[dc],sDetailHeading,448,616,96,40,0
 stdcall Button,[dc],sDetailMcmod,554,616,106,40,0
 stdcall Button,[dc],sModWebsite,670,616,172,40,0
 stdcall Button,[dc],sPackInstall,862,616,226,40,1
 jmp .status
.local:
 stdcall Card,252,185,836,428,18
 stdcall Text,[dc],sPackIsolated,280,201,776,40,[fBody],C_MUTED
 stdcall Button,[dc],sPackPlay,280,563,210,40,1
 stdcall Button,[dc],sRefresh,506,563,132,40,0
 stdcall Button,[dc],sPackOpenModsDir,654,563,214,40,0
 stdcall Button,[dc],sPackDelete,884,563,176,40,0
 jmp .status
.import:
 stdcall Card,252,185,836,428,18
 stdcall Text,[dc],sPackImportFormats,280,201,776,30,[fBody],C_MUTED
 cmp [packImportReady],1
 je .preview
 stdcall Text,[dc],sPackImportEmpty,280,290,776,42,[fMedium],C_INK
 stdcall Button,[dc],sPackChooseArchive,280,360,240,44,1
 stdcall Button,[dc],sPackExtraModsDir,540,360,220,44,0
 stdcall TextDraw,packExtraModsRoot,280,424,776,24,[fMonoSmall],T_MUTED,DT_LEFT+DT_PATH_ELLIPSIS,0
 jmp .status
.preview:
 stdcall Text,[dc],sPackImportArchive,280,252,154,24,[fSmall],C_MUTED
 stdcall TextDraw,packImportArchiveW,440,252,624,26,[fBody],C_INK,DT_LEFT+DT_PATH_ELLIPSIS,0
 stdcall Text,[dc],sPackImportFormat,280,296,154,24,[fSmall],C_MUTED
 mov eax,[packImportFormat]
 dec eax
 cmp eax,3
 ja .status
 stdcall Text,[dc],dword [packFormatNames+eax*4],440,296,624,26,[fBody],C_INK
 stdcall Text,[dc],sPackImportName,280,340,154,24,[fSmall],C_MUTED
 stdcall Text,[dc],packImportNameW,440,340,624,26,[fBody],C_INK
 stdcall Text,[dc],sPackImportVersion,280,374,154,24,[fSmall],C_MUTED
 stdcall Text,[dc],packImportVersionW,440,374,624,26,[fBody],C_INK
 stdcall Text,[dc],sPackImportFolder,280,416,154,26,[fSmall],C_MUTED
 stdcall Field,440,410,624,38,[hPackImportFolder]
 stdcall Text,[dc],sPackImportFolderHelp,440,454,624,22,[fSmall],C_MUTED
 stdcall Text,[dc],packImportCountsW,440,480,624,22,[fSmall],C_MUTED
 stdcall TextDraw,packRoot,280,508,776,20,[fMonoSmall],T_MUTED,DT_LEFT+DT_PATH_ELLIPSIS,0
 stdcall TextDraw,packExtraModsRoot,280,530,776,20,[fMonoSmall],T_MUTED,DT_LEFT+DT_PATH_ELLIPSIS,0
 mov eax,sPackSkipMissingOff
 xor edx,edx
 cmp [pkSkipMissing],0
 je @f
 mov eax,sPackSkipMissingOn
 mov edx,1
@@:
 stdcall Button,[dc],eax,280,558,344,38,edx
 stdcall Button,[dc],sPackExtraModsDir,638,558,206,38,0
 cmp [pkBlockedCount],0
 jne .showCfBtn
 cmp [pkLastBlockedProj],0
 je @f
.showCfBtn:
 stdcall Button,[dc],sPackOpenCfPage,858,558,206,38,0
@@:
 stdcall Button,[dc],sPackImportStart,252,620,220,42,1
 stdcall Button,[dc],sPackImportReset,492,620,172,42,0
 jmp .status
.fullImport:
 stdcall PaintLiImport,[dc]
 jmp .status
.export:
 stdcall PaintPackExport,[dc]
.status:
 stdcall StatusLine,254,676,830,32
 stdcall BusyBar,254,664,834
 ret
endp
proc PackOpenWebsite uses ebx
 mov eax,[packSelectedProject]
 cmp eax,[packProjectCount]
 jae .done
 imul eax,MP_SIZE
 lea ebx,[packProjects+eax+MP_URL]
 cmp byte [ebx],0
 je .done
 invoke MultiByteToWideChar,65001,0,ebx,-1,packUiWide,2048
 invoke ShellExecuteW,[hWnd],openVerb,packUiWide,0,0,SW_SHOWNORMAL
.done:
 ret
endp
proc ClickPacks uses ebx,x,y
 cmp [detailActive],0
 je .normal
 stdcall ClickProjectDetail,[x],[y]
 ret
.normal:
 cmp [busy],0
 je .tabs
 cmp [y],124
 jb .done
 cmp [y],166
 ja .busySearch
 cmp [x],252
 jb .done
 cmp [x],892
 jb .tabs
 cmp [x],916
 jb .done
 cmp [x],1088
 ja .done
 jmp .cancel
.busySearch:
 ; Opening extra-mods / blocked CF page / local mods folder remains usable while loading.
 cmp [packTab],1
 je .busyLocalFolder
 cmp [packTab],2
 je .busyImportHelper
 cmp [packTab],0
 jne .done
 cmp [y],208
 jb .done
 cmp [y],250
 ja .busyBrowseExtra
 cmp [x],926
 jb .done
 cmp [x],1064
 ja .done
.cancel:
if defined OFFSET_BROWSE_DEFAULTS
 cmp [workerCallback],PackWorker
 jne .done
end if
 mov [modCancel],1
 mov [engineCancel],1
 ret
.busyLocalFolder:
 cmp [y],563
 jb .done
 cmp [y],603
 ja .done
 cmp [x],654
 jb .done
 cmp [x],868
 ja .done
 stdcall PackOpenLocalModsDir
 ret
.busyImportHelper:
 cmp [packImportReady],1
 je .busyImportPreview
 cmp [y],360
 jb .done
 cmp [y],404
 ja .done
 cmp [x],540
 jb .done
 cmp [x],760
 ja .done
 stdcall PackOpenExtraModsDir
 ret
.busyImportPreview:
 cmp [y],558
 jb .done
 cmp [y],596
 ja .done
 cmp [x],638
 jb .done
 cmp [x],844
 jbe .doOpenExtraBusy
 cmp [x],858
 jb .done
 cmp [x],1064
 ja .done
 stdcall PackOpenBlockedCfPage
 ret
.doOpenExtraBusy:
 stdcall PackOpenExtraModsDir
 ret
.busyBrowseExtra:
 ; External links (MCMOD / Website) remain usable while non-pack workers run.
 cmp [workerCallback],PackWorker
 je .done
 cmp [y],616
 jb .done
 cmp [y],656
 ja .done
 cmp [x],554
 jb .done
 cmp [x],660
 jbe .mcmod
 cmp [x],670
 jb .done
 cmp [x],842
 jbe .website
 ret
.tabs:
 cmp [y],124
 jb .done
 cmp [y],166
 ja .body
 cmp [x],916
 jae .import
 cmp [x],252
 jb .done
 cmp [x],892
 jae .done
 mov eax,[x]
 sub eax,252
 imul eax,5
 xor edx,edx
 mov ecx,640
 div ecx
 cmp eax,[packTab]
 je .done
 mov [packTab],eax
 stdcall StartTransition
 stdcall SyncPage
 jmp .done
.import:
 cmp [x],1088
 ja .done
 cmp [packTab],4
 je .exportChoose
 cmp [packTab],3
 je .liBrowse
 stdcall PackImportLocal
 ret
.liBrowse:
 stdcall LiUiBrowse
 ret
.exportChoose:
 stdcall PackExportUiChoose
 ret
.body:
 cmp [busy],0
 jne .done
 cmp [packTab],4
 je .exportBody
 cmp [packTab],3
 je .fullImportBody
 cmp [packTab],2
 je .importBody
 cmp [packTab],0
 jne .local
 cmp [y],208
 jb .done
 cmp [y],250
 ja .bottom
 cmp [x],926
 jb .done
 cmp [x],1064
 ja .done
 mov [packOffset],0
 stdcall PackBeginSearch
 ret
.bottom:
 cmp [y],616
 jb .done
 cmp [y],656
 ja .done
 cmp [x],252
 jb .done
 cmp [x],340
 jbe .prev
 cmp [x],350
 jb .done
 cmp [x],438
 jbe .next
 cmp [x],448
 jb .done
 cmp [x],544
 jbe .detail
 cmp [x],554
 jb .done
 cmp [x],660
 jbe .mcmod
 cmp [x],670
 jb .done
 cmp [x],842
 jbe .website
 cmp [x],862
 jb .done
 cmp [x],1088
 ja .done
 stdcall PackBuildPaths
 test eax,eax
 jz .done
 mov [packUiResult],0
 mov [packUiAction],3
 stdcall StartWorker,PackWorker
 ret
.prev:
 cmp [packOffset],20
 jb .done
 sub [packOffset],20
 stdcall PackBeginSearch
 ret
.next:
 mov eax,[packOffset]
 add eax,20
 cmp eax,[packTotal]
 jae .done
 mov [packOffset],eax
 stdcall PackBeginSearch
 ret
.detail:
 mov eax,[packSelectedProject]
 cmp eax,[packProjectCount]
 jae .done
 imul eax,MP_SIZE
 add eax,packProjects
 stdcall DetailOpen,eax,[packProvider],1
 ret
.mcmod:
 mov eax,[packSelectedProject]
 cmp eax,[packProjectCount]
 jae .done
 imul eax,MP_SIZE
 add eax,packProjects+MP_TITLE
 stdcall OpenMcmodQuery,eax
 ret
.website:
 stdcall PackOpenWebsite
 ret
.local:
 cmp [y],563
 jb .done
 cmp [y],603
 ja .done
 cmp [x],280
 jb .done
 cmp [x],490
 jbe .activate
 cmp [x],506
 jb .done
 cmp [x],638
 jbe .rescanLocal
 cmp [x],654
 jb .done
 cmp [x],868
 jbe .openLocalMods
 cmp [x],884
 jb .done
 cmp [x],1060
 ja .done
 stdcall PackDeleteSelected
 ret
.openLocalMods:
 stdcall PackOpenLocalModsDir
 ret
.rescanLocal:
 stdcall PackScanLocal
 jmp .redraw
.activate:
 stdcall PackActivateSelected
 ret
.importBody:
 cmp [packImportReady],1
 je .importActions
 cmp [y],360
 jb .done
 cmp [y],404
 ja .done
 cmp [x],280
 jb .done
 cmp [x],520
 jbe .chooseArchive
 cmp [x],540
 jb .done
 cmp [x],760
 ja .done
 stdcall PackOpenExtraModsDir
 ret
.chooseArchive:
 stdcall PackImportLocal
 ret
.importActions:
 ; Inner preview helpers row (y=558..596): Skip toggle | Open extra-mods | Open CF page
 cmp [y],558
 jb .done
 cmp [y],596
 ja .importFooterBtns
 cmp [x],280
 jb .done
 cmp [x],624
 jbe .toggleSkip
 cmp [x],638
 jb .done
 cmp [x],844
 jbe .openExtraMods
 cmp [x],858
 jb .done
 cmp [x],1064
 ja .done
 stdcall PackOpenBlockedCfPage
 ret
.toggleSkip:
 xor [pkSkipMissing],1
 jmp .redraw
.openExtraMods:
 stdcall PackOpenExtraModsDir
 ret
.importFooterBtns:
 cmp [y],620
 jb .done
 cmp [y],662
 ja .done
 cmp [x],252
 jb .done
 cmp [x],472
 jbe .importStart
 cmp [x],492
 jb .done
 cmp [x],664
 ja .done
 stdcall PackImportClear
 ret
.importStart:
 stdcall PackImportStart
 ret
.fullImportBody:
 stdcall ClickLiImport,[x],[y]
 ret
.exportBody:
 stdcall ClickPackExport,[x],[y]
 ret
.redraw:
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp

include 'launcher_import_ui.inc'
include 'pack_export_ui.inc'
