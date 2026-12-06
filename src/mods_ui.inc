; Original native mod browser UI (pure Modrinth + PCL-CE Chinese search + Prism mod update/switch).
section '.modui' data readable writeable
modDllFolder du '\mods',0
modUiDefault db '1.21.1',0
modUiKeyMessage db '请选择一个项目或文件。',0
modLocalSwitchMode dd 0
modLocalUpdateBuf rw 128

section '.moduc' code readable executable
proc CreateModControls uses ebx esi
    stdcall NewControl,editClass,ES_AUTOHSCROLL,204,628,232,262,24
    mov [hModQuery],eax
    mov [modControls],eax
    invoke SendMessageW,eax,EM_SETLIMITTEXT,120,0
    invoke SendMessageW,[hModQuery],1501h,0,sModQueryCue
    stdcall NewControl,editClass,ES_AUTOHSCROLL,205,288,232,122,24
    mov [hModGame],eax
    mov [modControls+4],eax
    invoke SendMessageW,eax,EM_SETLIMITTEXT,48,0
    invoke SetWindowTextA,[hModGame],modGameVersion
    stdcall NewControl,comboClass,CBS_DROPDOWNLIST+WS_VSCROLL,206,440,230,150,180
    mov [hModLoader],eax
    mov [modControls+8],eax
    xor esi,esi
.loaders:
    invoke SendMessageA,[hModLoader],CB_ADDSTRING,0,dword [modLoaderNames+esi*4]
    inc esi
    cmp esi,4
    jb .loaders
    invoke SendMessageW,[hModLoader],CB_SETCURSEL,0,0
    stdcall NewControl,listClass,LBS_NOTIFY+LBS_OWNERDRAWFIXED+LBS_HASSTRINGS+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,207,272,369,374,224
    mov [hModProjects],eax
    mov [modControls+12],eax
    stdcall Scale,54
    invoke SendMessageW,[hModProjects],LB_SETITEMHEIGHT,0,eax
    stdcall NewControl,listClass,LBS_NOTIFY+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,208,674,369,390,160
    mov [hModFiles],eax
    mov [modControls+16],eax
    stdcall NewControl,listClass,LBS_NOTIFY+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,209,272,262,794,280
    mov [hModLocal],eax
    mov [modControls+20],eax
    stdcall NewControl,listClass,LBS_NOTIFY+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,211,272,262,794,280
    mov [hModSwitch],eax
    mov [modControls+24],eax
    ret
endp

proc HideModControls uses esi
    xor esi,esi
.loop:
    invoke ShowWindow,dword [modControls+esi*4],SW_HIDE
    inc esi
    cmp esi,7
    jb .loop
    ret
endp

proc EnableModControls uses esi,enabled
    xor esi,esi
.loop:
    invoke EnableWindow,dword [modControls+esi*4],[enabled]
    inc esi
    cmp esi,7
    jb .loop
    ret
endp

proc ShowModControls
    stdcall ModSyncSelectedProfile
    cmp [modTab],1
    jbe .tabValid
    mov [modTab],0
.tabValid:
    cmp [modTab],0
    je .discover
    cmp [modLocalSwitchMode],0
    jne .showSwitch
    cmp [busy],0
    jne .showLocal
    cmp [muCheckedCount],0
    jne .showLocal
    stdcall ModsScan
    stdcall RefreshLocalList
.showLocal:
    invoke ShowWindow,[hModLocal],SW_SHOW
    ret
.showSwitch:
    invoke ShowWindow,[hModSwitch],SW_SHOW
    ret
.discover:
    mov [modLocalSwitchMode],0
    invoke ShowWindow,[hModQuery],SW_SHOW
    invoke ShowWindow,[hModGame],SW_SHOW
    invoke ShowWindow,[hModLoader],SW_SHOW
    invoke ShowWindow,[hModProjects],SW_SHOW
    invoke ShowWindow,[hModFiles],SW_SHOW
    ret
endp

proc ClearModResults
    mov [modProjectCount],0
    mov [modFileCount],0
    mov [modTotal],0
    mov [modSelectedProject],-1
    mov [modSelectedFile],-1
    invoke SendMessageW,[hModProjects],LB_RESETCONTENT,0,0
    invoke SendMessageW,[hModFiles],LB_RESETCONTENT,0,0
    invoke InvalidateRect,[hWnd],0,0
    ret
endp

proc ReadModInputs uses esi
    invoke GetWindowTextW,[hModQuery],modUiText,512
    invoke WideCharToMultiByte,65001,0,modUiText,-1,modQuery,512,0,0
    test eax,eax
    jz .bad
    invoke GetWindowTextA,[hModGame],modGameVersion,64
    test eax,eax
    jz .bad
    mov esi,modGameVersion
.version:
    lodsb
    test al,al
    jz .loader
    cmp al,'0'
    jb .punct
    cmp al,'9'
    jbe .version
    cmp al,'A'
    jb .punct
    cmp al,'Z'
    jbe .version
    cmp al,'a'
    jb .punct
    cmp al,'z'
    jbe .version
.punct:
    cmp al,'.'
    je .version
    cmp al,'-'
    je .version
    cmp al,'_'
    je .version
    jmp .bad
.loader:
    invoke SendMessageW,[hModLoader],CB_GETCURSEL,0,0
    cmp eax,3
    ja .bad
    invoke lstrcpyA,modLoader,dword [modLoaderNames+eax*4]
    mov eax,1
    ret
.bad:
    invoke lstrcpyW,statusText,sModBadFilter
    invoke InvalidateRect,[hWnd],0,0
    xor eax,eax
    ret
endp

proc BeginModSearch
    cmp [busy],0
    jne .done
if defined OFFSET_BROWSE_DEFAULTS
    mov [modDefaultAttempted],1
end if
    stdcall ReadModInputs
    test eax,eax
    jz .done
    stdcall ClearModResults
    mov [modAction],1
    stdcall StartWorker,ModWorker
.done:
    ret
endp

proc ModWorker uses ebx,param
    mov [modProvider],0
    mov ebx,[modAction]
    cmp ebx,1
    je .search
    cmp ebx,2
    je .versions
    cmp ebx,3
    je .download
    cmp ebx,4
    je .toggle
    cmp ebx,5
    je .trash
    cmp ebx,6
    je .checkUpdates
    cmp ebx,7
    je .updateAll
    cmp ebx,8
    je .fetchSwitch
    cmp ebx,9
    je .applySwitch
    jmp .finish
.trash:
    stdcall ModsTrash,[modSelectedLocal]
    jmp .finish
.toggle:
    stdcall ModsToggle,[modSelectedLocal]
    jmp .finish
.download:
    stdcall ModsInstall,[modSelectedFile]
    jmp .finish
.search:
    stdcall ModrinthSearch
    jmp .finish
.versions:
    stdcall ModrinthVersions
    jmp .finish
.checkUpdates:
    stdcall ModCheckUpdates,modGameVersion,modLoader
    jmp .finish
.updateAll:
    stdcall ModApplyAllUpdates
    jmp .finish
.fetchSwitch:
    stdcall ModFetchLocalVersions,[modSelectedLocal],modGameVersion,modLoader,[muSwitchAllMc]
    jmp .finish
.applySwitch:
    stdcall ModApplySwitch,[muSwitchSel]
.finish:
    invoke PostMessageW,[hWnd],WM_FINISHED,0,0
    ret
endp

proc RefreshModSwitchList uses ebx esi,hList
    invoke SendMessageW,[hList],LB_RESETCONTENT,0,0
    mov [muSwitchSel],-1
    xor esi,esi
.loop:
    cmp esi,[muSwitchCount]
    jae .sel
    imul ebx,esi,MF_SIZE
    add ebx,muSwitchFiles+MF_TITLE
    invoke MultiByteToWideChar,65001,0,ebx,-1,modUiText,2048
    invoke SendMessageW,[hList],LB_ADDSTRING,0,modUiText
    inc esi
    jmp .loop
.sel:
    cmp [muSwitchCount],0
    je .done
    mov [muSwitchSel],0
    invoke SendMessageW,[hList],LB_SETCURSEL,0,0
.done:
    ret
endp

proc ModFinishUI uses ebx esi edi
    cmp [modAction],0
    je .done
    cmp [modAction],1
    je .projects
    cmp [modAction],2
    je .files
    cmp [modAction],6
    je .checked
    cmp [modAction],8
    je .switchReady
    cmp [modAction],9
    je .switched
    cmp [modAction],7
    je .updatedAll
    stdcall ModUpdateReset
    stdcall ModsScan
    stdcall RefreshLocalList
    jmp .reset
.checked:
    stdcall RefreshLocalList
    jmp .reset
.switchReady:
    cmp [muSwitchCount],0
    je .switchEmpty
    mov [modLocalSwitchMode],1
    stdcall RefreshModSwitchList,[hModSwitch]
    jmp .reset
.switchEmpty:
    cmp [modLocalSwitchMode],0
    je .reset
    stdcall RefreshModSwitchList,[hModSwitch]
    jmp .reset
.switched:
    mov [modLocalSwitchMode],0
    stdcall ModSwitchReset
    stdcall ModUpdateReset
    stdcall ModsScan
    stdcall RefreshLocalList
    jmp .reset
.updatedAll:
    stdcall ModUpdateReset
    stdcall ModsScan
    stdcall RefreshLocalList
    jmp .reset
.projects:
    invoke SendMessageW,[hModProjects],LB_RESETCONTENT,0,0
    xor esi,esi
.projectLoop:
    cmp esi,[modProjectCount]
    jae .reset
    imul ebx,esi,MP_SIZE
    add ebx,modProjects+MP_TITLE
    invoke MultiByteToWideChar,65001,0,ebx,-1,modUiText,2048
    invoke SendMessageW,[hModProjects],LB_ADDSTRING,0,modUiText
    inc esi
    jmp .projectLoop
.files:
    invoke SendMessageW,[hModFiles],LB_RESETCONTENT,0,0
    xor esi,esi
.fileLoop:
    cmp esi,[modFileCount]
    jae .selectFile
    imul ebx,esi,MF_SIZE
    add ebx,modFiles+MF_TITLE
    invoke MultiByteToWideChar,65001,0,ebx,-1,modUiText,2048
    invoke SendMessageW,[hModFiles],LB_ADDSTRING,0,modUiText
    inc esi
    jmp .fileLoop
.selectFile:
    cmp [modFileCount],0
    je .reset
    mov [modSelectedFile],0
    invoke SendMessageW,[hModFiles],LB_SETCURSEL,0,0
.reset:
    mov [modAction],0
.done:
    ret
endp

; Formats local mod row [index] into modUiText, appending update status when checked.
proc ModFormatLocalRow uses ebx esi,index
    mov eax,[index]
    imul ebx,eax,ML_SIZE
    add ebx,modLocals
    mov edx,sModOnPrefix
    cmp dword [ebx+ML_DISABLED],0
    je .prefix
    mov edx,sModOffPrefix
.prefix:
    invoke lstrcpyW,modUiText,edx
    invoke lstrcatW,modUiText,ebx
    mov eax,[index]
    cmp eax,[muCheckedCount]
    jae .done
    imul esi,eax,MU_SIZE
    add esi,muItems
    cmp dword [esi+MU_VALID],2
    je .hasUpd
    cmp dword [esi+MU_VALID],1
    jne .done
    invoke lstrcatW,modUiText,sModLatestTag
    ret
.hasUpd:
    invoke lstrcatW,modUiText,sModUpdTag
    lea eax,[esi+MU_UPD_VER]
    invoke MultiByteToWideChar,65001,0,eax,-1,modLocalUpdateBuf,128
    invoke lstrcatW,modUiText,modLocalUpdateBuf
.done:
    ret
endp

proc RefreshLocalList uses ebx esi edi
    invoke SendMessageW,[hModLocal],LB_RESETCONTENT,0,0
    mov [modSelectedLocal],-1
    xor esi,esi
.loop:
    cmp esi,[modLocalCount]
    jae .done
    stdcall ModFormatLocalRow,esi
    invoke SendMessageW,[hModLocal],LB_ADDSTRING,0,modUiText
    inc esi
    jmp .loop
.done:
    ret
endp

proc ModCommand uses ebx esi,wparam
    cmp [detailActive],0
    jne .done
    cmp [currentPage],4
    jne .done
    cmp [busy],0
    jne .done
    mov eax,[wparam]
    mov edx,eax
    shr edx,16
    and eax,0FFFFh
    cmp eax,205
    je .gameFilter
    cmp eax,206
    je .loaderFilter
    cmp eax,207
    je .project
    cmp eax,208
    je .file
    cmp eax,209
    je .local
    cmp eax,211
    je .switchSel
    jmp .done
.gameFilter:
    cmp edx,EN_CHANGE
    jne .done
    jmp .clear
.loaderFilter:
    cmp edx,CBN_SELCHANGE
    jne .done
.clear:
    mov [modOffset],0
    stdcall ClearModResults
    jmp .done
.project:
    cmp edx,LBN_SELCHANGE
    jne .done
    invoke SendMessageW,[hModProjects],LB_GETCURSEL,0,0
    cmp eax,[modProjectCount]
    jae .done
    mov [modSelectedProject],eax
    mov [modSelectedFile],-1
    mov [modFileCount],0
    invoke SendMessageW,[hModFiles],LB_RESETCONTENT,0,0
    stdcall ReadModInputs
    test eax,eax
    jz .done
    mov [modAction],2
    stdcall StartWorker,ModWorker
    jmp .done
.file:
    cmp edx,LBN_SELCHANGE
    jne .done
    invoke SendMessageW,[hModFiles],LB_GETCURSEL,0,0
    mov [modSelectedFile],eax
    jmp .redraw
.local:
    cmp edx,LBN_SELCHANGE
    jne .done
    invoke SendMessageW,[hModLocal],LB_GETCURSEL,0,0
    mov [modSelectedLocal],eax
    jmp .redraw
.switchSel:
    cmp edx,LBN_SELCHANGE
    jne .done
    invoke SendMessageW,[hModSwitch],LB_GETCURSEL,0,0
    mov [muSwitchSel],eax
.redraw:
    invoke InvalidateRect,[hWnd],0,0
.done:
    ret
endp

proc DrawModProject uses ebx esi edi,info
    locals
        topY dd ?
        rowWidth dd ?
        savedGfx dd ?
        savedDC dd ?
        savedX dd ?
        savedY dd ?
    endl
    mov ebx,[info]
    cmp dword [ebx+4],207
    jne .done
    mov eax,[gfx]
    mov [savedGfx],eax
    mov eax,[gfxDC]
    mov [savedDC],eax
    mov eax,[gOffX]
    mov [savedX],eax
    mov eax,[gOffY]
    mov [savedY],eax
    mov [gOffX],0
    mov [gOffY],0
    invoke MulDiv,dword [ebx+32],96,[dpi]
    mov [topY],eax
    mov ecx,[ebx+36]
    sub ecx,[ebx+28]
    invoke MulDiv,ecx,96,[dpi]
    mov [rowWidth],eax
    stdcall GfxBegin,dword [ebx+24]
    stdcall FillRR,0,[topY],[rowWidth],54,0,A_CARD
    test dword [ebx+16],ODS_SELECTED
    jz .content
    mov eax,[topY]
    add eax,2
    mov ecx,[rowWidth]
    sub ecx,6
    stdcall FillRR,2,eax,ecx,50,10,[themeAccentSoft]
    mov eax,[topY]
    add eax,14
    stdcall FillRR,6,eax,3,26,1,[themeAccentARGB]
.content:
    mov eax,[ebx+8]
    cmp eax,[modProjectCount]
    jae .restore
    imul esi,eax,MP_SIZE
    add esi,modProjects
    lea eax,[esi+MP_TITLE]
    invoke MultiByteToWideChar,65001,0,eax,-1,modUiText,2048
    mov eax,[topY]
    add eax,6
    mov edx,[rowWidth]
    sub edx,34
    stdcall Text,0,modUiText,16,eax,edx,24,[fBodyStrong],C_INK
    lea eax,[esi+MP_DESC]
    invoke MultiByteToWideChar,65001,0,eax,-1,modUiDetail,2048
    mov eax,[topY]
    add eax,29
    mov edx,[rowWidth]
    sub edx,34
    stdcall Text,0,modUiDetail,16,eax,edx,20,[fSmall],C_MUTED
.restore:
    stdcall GfxEnd
    mov eax,[savedGfx]
    mov [gfx],eax
    mov eax,[savedDC]
    mov [gfxDC],eax
    mov eax,[savedX]
    mov [gOffX],eax
    mov eax,[savedY]
    mov [gOffY],eax
.done:
    ret
endp

proc PaintMods uses ebx esi,dc
    cmp [detailActive],0
    je .normal
    stdcall PaintProjectDetail,[dc]
    ret
.normal:
    stdcall PageHeader,eyebrowMods,sModHeading,5
    mov [segLabels],sModDiscover
    mov [segLabels+4],sModLocal
    stdcall Segmented,252,124,340,42,2,3,segLabels,[modTab],[fBody]
    cmp [modTab],0
    je .discover
    jmp .local
.discover:
    mov [segLabels],sModSortRel
    mov [segLabels+4],sModSortDl
    mov [segLabels+8],sModSortUpd
    stdcall Segmented,758,124,330,42,3,11,segLabels,[modSort],[fSmall]
    stdcall Card,252,185,836,123,18
    stdcall Text,[dc],sModGame,280,195,150,26,[fSmall],C_MUTED
    stdcall Text,[dc],sModLoader,440,195,160,26,[fSmall],C_MUTED
    stdcall Text,[dc],sModKeyword,620,195,270,26,[fSmall],C_MUTED
    stdcall Field,278,224,142,40,[hModGame]
    stdcall Field,618,224,282,40,[hModQuery]
    mov eax,sModSearch
    cmp [busy],0
    je .searchButton
    cmp [workerCallback],ModWorker
    jne .searchButton
    mov eax,sModCancel
.searchButton:
    stdcall Button,[dc],eax,916,223,148,42,1
    stdcall Text,[dc],sModLoaderNote,280,276,775,23,[fSmall],C_MUTED
    stdcall Card,252,328,406,278,18
    stdcall Card,670,328,418,278,18
    mov eax,[modOffset]
    xor edx,edx
    mov ecx,20
    div ecx
    inc eax
    cinvoke wsprintfW,modUiText,modCountFormat,[modTotal],eax
    stdcall Text,[dc],modUiText,278,337,365,25,[fSmall],C_MUTED
    stdcall Text,[dc],sModFiles,690,337,370,25,[fMedium],C_INK
    mov eax,[modSelectedFile]
    cmp eax,[modFileCount]
    jae .noVersion
    imul ebx,eax,MF_SIZE
    add ebx,modFiles
    cmp dword [ebx+MF_REQUIRED],0
    jne .hasDependencies
    stdcall Text,[dc],sModNoDeps,690,533,374,30,[fSmall],C_MUTED
    jmp .dependencyLink
.hasDependencies:
    lea eax,[ebx+MF_DEPS]
    invoke MultiByteToWideChar,65001,0,eax,-1,modUiText,2048
    stdcall Text,[dc],modUiText,690,533,374,30,[fSmall],C_MUTED
.dependencyLink:
    stdcall HotAdd,690,565,370,26
    stdcall HoverLevel,eax
    mov ecx,[themeAccentText]
    test eax,eax
    jz @f
    stdcall Mix,[themeAccentText],T_INK,eax
    mov ecx,eax
@@:
    stdcall Text,[dc],sModDependencies,690,565,370,26,[fSmall],ecx
    jmp .buttons
.noVersion:
    stdcall Text,[dc],sModSelectPrompt,690,538,374,40,[fSmall],C_MUTED
.buttons:
    stdcall Button,[dc],sModPrev,252,616,92,38,0
    stdcall Button,[dc],sModNext,352,616,92,38,0
    stdcall Button,[dc],sDetailHeading,452,616,96,38,0
    stdcall Button,[dc],sDetailMcmod,556,616,102,38,0
    stdcall Button,[dc],sModWebsite,670,612,172,44,0
    stdcall Button,[dc],sModDownload,862,612,226,44,1
    stdcall StatusLine,254,676,830,32
    stdcall BusyBar,254,664,834
    ret
.local:
    stdcall Card,252,185,836,428,18
    stdcall CornerTicks,252,185,836,428,[themeCrossARGB]
    cmp [modLocalSwitchMode],0
    jne .localSwitch
    cinvoke wsprintfW,modUiText,modLocalFormat,[modLocalCount]
    stdcall Text,[dc],modUiText,280,199,760,28,[fTitle],C_INK
    stdcall ModsDataRoot,modUiText,2048
    test eax,eax
    jz .localButtons
    stdcall TextDraw,modUiText,281,230,776,22,[fMonoSmall],T_MUTED,DT_LEFT+DT_PATH_ELLIPSIS,0
.localButtons:
    stdcall LineA,272,550,1066,550,A_DIVIDER,10
    mov eax,sModCheckUpd
    cmp [busy],0
    je @f
    cmp [workerCallback],ModWorker
    jne @f
    mov eax,sModCancel
@@:
    stdcall Button,[dc],eax,280,563,146,40,1
    stdcall Button,[dc],sModUpdAll,438,563,146,40,0
    stdcall Button,[dc],sModSwitchVer,596,563,146,40,0
    stdcall Button,[dc],sModToggle,754,563,146,40,0
    stdcall Button,[dc],sModTrash,912,563,144,40,0
    stdcall Text,[dc],sModTrashHelp,254,624,490,30,[fSmall],C_MUTED
    stdcall Button,[dc],sModRescan,760,620,120,38,0
    stdcall Button,[dc],sModOpenFolder,892,620,196,38,0
    jmp .footer
.localSwitch:
    stdcall Text,[dc],sModSwitchVer,280,199,580,28,[fTitle],C_INK
    mov eax,sModAllMc
    cmp [muSwitchAllMc],0
    je @f
    mov eax,sModCurMc
@@:
    stdcall Button,[dc],eax,896,197,170,34,0
    mov eax,[muSwitchLocal]
    cmp eax,[modLocalCount]
    jae @f
    imul eax,ML_SIZE
    add eax,modLocals
    stdcall TextDraw,eax,281,232,590,22,[fMonoSmall],T_MUTED,DT_LEFT+DT_PATH_ELLIPSIS,0
@@:
    stdcall LineA,272,550,1066,550,A_DIVIDER,10
    mov eax,sModSwitchApply
    cmp [busy],0
    je @f
    cmp [workerCallback],ModWorker
    jne @f
    mov eax,sModCancel
@@:
    stdcall Button,[dc],eax,280,563,230,40,1
    stdcall Button,[dc],sModSwitchBack,530,563,180,40,0
.footer:
    stdcall StatusLine,254,676,830,32
    stdcall BusyBar,254,664,834
    ret
endp

proc OpenModWebsite uses ebx
    mov eax,[modSelectedProject]
    cmp eax,[modProjectCount]
    jae .none
    imul ebx,eax,MP_SIZE
    add ebx,modProjects+MP_URL
    cmp byte [ebx],0
    je .none
    invoke MultiByteToWideChar,65001,0,ebx,-1,modUiText,2048
    test eax,eax
    jz .none
    invoke ShellExecuteW,[hWnd],openVerb,modUiText,0,0,SW_SHOWNORMAL
    ret
.none:
    stdcall SetStatusA,modUiKeyMessage
    ret
endp

proc ClickMods uses ebx esi edi,x,y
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
    ja .busyCancel
    cmp [x],252
    jb .done
    cmp [x],592
    jb .tabs
    jmp .done
.busyCancel:
    cmp [modTab],0
    jne .busyLocalCancel
    cmp [y],223
    jb .busyDiscoverExtra
    cmp [y],265
    ja .busyDiscoverExtra
    cmp [x],916
    jb .done
    cmp [x],1064
    ja .done
if defined OFFSET_BROWSE_DEFAULTS
    cmp [workerCallback],ModWorker
    jne .done
end if
    mov [modCancel],1
    jmp .done
.busyDiscoverExtra:
    ; Read-only links (MCMOD, Website, Dependencies) remain usable when another worker is loading.
    cmp [workerCallback],ModWorker
    je .done
    cmp [y],565
    jb .done
    cmp [y],592
    jbe .lower
    cmp [y],612
    jb .done
    cmp [y],656
    ja .done
    cmp [x],556
    jb .done
    cmp [x],658
    jbe .mcmod
    cmp [x],670
    jb .done
    cmp [x],842
    jbe .website
    jmp .done
.busyLocalCancel:
    ; Open mods folder remains available unless VmLoaderWorker is redirecting gameDir.
    cmp [y],620
    jb .busyLocalRow
    cmp [y],658
    ja .done
    cmp [x],892
    jb .done
    cmp [x],1088
    ja .done
    cmp [workerCallback],VmLoaderWorker
    je .done
    jmp .folder
.busyLocalRow:
    cmp [y],563
    jb .done
    cmp [y],603
    ja .done
    cmp [x],280
    jb .done
    mov eax,426
    cmp [modLocalSwitchMode],0
    je @f
    mov eax,510
@@:
    cmp [x],eax
    ja .done
if defined OFFSET_BROWSE_DEFAULTS
    cmp [workerCallback],ModWorker
    jne .done
end if
    mov [modCancel],1
    jmp .done
.tabs:
    cmp [y],124
    jb .done
    cmp [y],166
    ja .body
    cmp [x],252
    jb .done
    cmp [x],592
    jae .sortBar
    mov eax,[x]
    sub eax,252
    xor edx,edx
    mov ecx,170
    div ecx
    cmp eax,[modTab]
    je .redraw
    mov [modTab],eax
    mov [modLocalSwitchMode],0
    stdcall StartTransition
    stdcall SyncPage
    jmp .redraw
.sortBar:
    cmp [busy],0
    jne .done
    cmp [modTab],0
    jne .done
    cmp [x],758
    jb .done
    cmp [x],1088
    jae .done
    mov eax,[x]
    sub eax,758
    xor edx,edx
    mov ecx,110
    div ecx
    cmp eax,2
    ja .done
    cmp eax,[modSort]
    je .done
    mov [modSort],eax
    mov [modOffset],0
    stdcall BeginModSearch
    jmp .done
.body:
    cmp [busy],0
    jne .done
    cmp [modTab],0
    je .discover
    jmp .local
.discover:
    cmp [y],223
    jb .done
    cmp [y],265
    ja .lower
    cmp [x],916
    jb .done
    cmp [x],1064
    ja .done
    mov [modOffset],0
    stdcall BeginModSearch
    jmp .done
.lower:
    cmp [y],565
    jb .done
    cmp [y],592
    ja .bottom
    cmp [x],690
    jb .done
    mov eax,[modSelectedFile]
    cmp eax,[modFileCount]
    jae .done
    imul ebx,eax,MF_SIZE
    cmp dword [modFiles+ebx+MF_REQUIRED],0
    jne .showDependencies
    invoke lstrcpyW,modUiText,sModNoDeps
    jmp .dependencyDialog
.showDependencies:
    lea eax,[modFiles+ebx+MF_DEPS]
    invoke MultiByteToWideChar,65001,0,eax,-1,modUiText,2048
.dependencyDialog:
    invoke MessageBoxW,[hWnd],modUiText,sModDependencies,MB_OK+MB_ICONINFORMATION
    jmp .done
.bottom:
    cmp [y],612
    jb .done
    cmp [y],656
    ja .done
    cmp [x],252
    jb .done
    cmp [x],344
    jbe .prev
    cmp [x],352
    jb .done
    cmp [x],444
    jbe .next
    cmp [x],452
    jb .done
    cmp [x],548
    jbe .details
    cmp [x],556
    jb .done
    cmp [x],658
    jbe .mcmod
    cmp [x],670
    jb .done
    cmp [x],842
    jbe .website
    cmp [x],862
    jb .done
    cmp [x],1088
    ja .done
    mov eax,[modSelectedFile]
    cmp eax,[modFileCount]
    jae .done
    mov [modAction],3
    stdcall StartWorker,ModWorker
    jmp .done
.website:
    stdcall OpenModWebsite
    jmp .done
.details:
    mov eax,[modSelectedProject]
    cmp eax,[modProjectCount]
    jae .done
    imul eax,MP_SIZE
    add eax,modProjects
    stdcall DetailOpen,eax,0,0
    ret
.mcmod:
    mov eax,[modSelectedProject]
    cmp eax,[modProjectCount]
    jae .done
    imul eax,MP_SIZE
    add eax,modProjects+MP_TITLE
    stdcall OpenMcmodQuery,eax
    ret
.prev:
    cmp [modOffset],20
    jb .done
    sub [modOffset],20
    stdcall BeginModSearch
    jmp .done
.next:
    mov eax,[modOffset]
    add eax,20
    cmp eax,[modTotal]
    jae .done
    mov [modOffset],eax
    stdcall BeginModSearch
    jmp .done
.local:
    cmp [modLocalSwitchMode],0
    jne .localSwitchClick
    ; Inner action row y=563..603
    cmp [y],563
    jb .done
    cmp [y],603
    ja .localFooter
    cmp [x],280
    jb .done
    cmp [x],426
    jbe .checkUpd
    cmp [x],438
    jb .done
    cmp [x],584
    jbe .updAll
    cmp [x],596
    jb .done
    cmp [x],742
    jbe .switchVer
    cmp [x],754
    jb .done
    cmp [x],900
    jbe .toggle
    cmp [x],912
    jb .done
    cmp [x],1056
    ja .done
    mov eax,[modSelectedLocal]
    cmp eax,[modLocalCount]
    jae .done
    invoke MessageBoxW,[hWnd],sModTrashQuestion,sModTrash,MB_YESNO+MB_ICONQUESTION+MB_DEFBUTTON2
    cmp eax,IDYES
    jne .done
    mov [modAction],5
    stdcall StartWorker,ModWorker
    jmp .done
.checkUpd:
    stdcall ReadModInputs
    mov [modAction],6
    stdcall StartWorker,ModWorker
    jmp .done
.updAll:
    mov [modAction],7
    stdcall StartWorker,ModWorker
    jmp .done
.switchVer:
    mov eax,[modSelectedLocal]
    cmp eax,[modLocalCount]
    jae .done
    stdcall ReadModInputs
    mov [muSwitchAllMc],0
    mov [modAction],8
    stdcall StartWorker,ModWorker
    jmp .done
.toggle:
    mov eax,[modSelectedLocal]
    cmp eax,[modLocalCount]
    jae .done
    mov [modAction],4
    stdcall StartWorker,ModWorker
    jmp .done
.localFooter:
    cmp [y],620
    jb .done
    cmp [y],658
    ja .done
    cmp [x],760
    jb .done
    cmp [x],880
    jbe .scan
    cmp [x],892
    jb .done
    cmp [x],1088
    ja .done
    jmp .folder
.scan:
    stdcall ModUpdateReset
    stdcall ModsScan
    stdcall RefreshLocalList
    jmp .redraw
.folder:
    stdcall ModsDataRoot,modUiText,2048
    test eax,eax
    jz .done
    invoke lstrcatW,modUiText,modDllFolder
    stdcall EnsureDirectory,modUiText
    invoke ShellExecuteW,[hWnd],openVerb,modUiText,0,0,SW_SHOWNORMAL
    jmp .done
.localSwitchClick:
    ; Toggle All MC versions button at (896,197,170,34)
    cmp [y],197
    jb .done
    cmp [y],231
    ja .switchButtons
    cmp [x],896
    jb .done
    cmp [x],1066
    ja .done
    xor [muSwitchAllMc],1
    mov eax,[muSwitchLocal]
    mov [modSelectedLocal],eax
    mov [modAction],8
    stdcall StartWorker,ModWorker
    jmp .done
.switchButtons:
    cmp [y],563
    jb .done
    cmp [y],603
    ja .done
    cmp [x],280
    jb .done
    cmp [x],510
    jbe .applySwitch
    cmp [x],530
    jb .done
    cmp [x],710
    ja .done
    mov [modLocalSwitchMode],0
    stdcall SyncPage
    jmp .redraw
.applySwitch:
    mov eax,[muSwitchSel]
    cmp eax,[muSwitchCount]
    jae .done
    mov [modAction],9
    stdcall StartWorker,ModWorker
    jmp .done
.redraw:
    invoke InvalidateRect,[hWnd],0,0
.done:
    ret
endp
