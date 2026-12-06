; Unified Version Hub right inspector panel (x=498..1088, y=185..660).
; Integrates Overview, Prism Game/Loader Version Switch, Local Mods (Update/Switch), and Settings.
section '.vmpd' data readable writeable
vmActive dd 0
vmTab dd 0
vmDraftIsolate dd 0
hVmName dd 0
hVmJava dd 0
hVmMemory dd 0
vmEyebrow du 'VERSION / MANAGE',0
vmSlash du '\',0
vmModsSuffix du '\mods',0
vmSavesSuffix du '\saves',0
vmLogsSuffix du '\logs',0
vmResourcesSuffix du '\resourcepacks',0
vmFolderSuffixes dd 0,0,vmModsSuffix,vmSavesSuffix,vmLogsSuffix,vmResourcesSuffix
vmRootW rw 1024
vmIdA rb 128
vmDataDirW rw 2048
vmTitleW rw 256
vmBaseW rw 128
vmTextW rw 2048
vmMemoryText rw 16

section '.vmpc' code readable executable
 nop

proc CreateVersionPageControls
 stdcall NewControl,editClass,ES_AUTOHSCROLL,601,622,252,434,24
 mov [hVmName],eax
 invoke SendMessageW,eax,EM_SETLIMITTEXT,36,0
 stdcall NewControl,editClass,ES_AUTOHSCROLL,602,622,306,270,24
 mov [hVmJava],eax
 invoke SendMessageW,eax,EM_SETLIMITTEXT,1000,0
 stdcall NewControl,editClass,ES_NUMBER+ES_AUTOHSCROLL,603,622,382,140,24
 mov [hVmMemory],eax
 invoke SendMessageW,eax,EM_SETLIMITTEXT,10,0
 stdcall CreateVmModsControls
 if defined OFFSET_LOADER_CHANGE
 stdcall VmLoaderCreate
 end if
 ret
endp

proc HideVersionPageControls
 invoke ShowWindow,[hVmName],SW_HIDE
 invoke ShowWindow,[hVmJava],SW_HIDE
 invoke ShowWindow,[hVmMemory],SW_HIDE
 stdcall VmModsHide
 if defined OFFSET_LOADER_CHANGE
 stdcall VmLoaderHide
 end if
 ret
endp

proc EnableVersionPageControls,enabled
 invoke EnableWindow,[hVmName],[enabled]
 invoke EnableWindow,[hVmJava],[enabled]
 invoke EnableWindow,[hVmMemory],[enabled]
 stdcall VmModsEnable,[enabled]
 if defined OFFSET_LOADER_CHANGE
 stdcall VmLoaderEnable,[enabled]
 end if
 ret
endp

proc VersionPageFillControls
 invoke SetWindowTextW,[hVmName],vsNameW
 invoke SetWindowTextW,[hVmJava],vsJavaW
 cinvoke wsprintfW,vmMemoryText,fmtNum,[vsMemory]
 invoke SetWindowTextW,[hVmMemory],vmMemoryText
 mov eax,[vsIsolate]
 mov [vmDraftIsolate],eax
 ret
endp

proc VersionPageUpdateContext
 invoke lstrcpyW,vmRootW,vsRootW
 invoke lstrcpyA,vmIdA,vsIdA
 invoke lstrcpyW,vmDataDirW,vsDataDirW
 invoke MultiByteToWideChar,65001,8,vmIdA,-1,vmTitleW,256
 cmp word [vsNameW],0
 je .base
 invoke lstrcpyW,vmTitleW,vsNameW
.base:
 invoke MultiByteToWideChar,65001,8,vsBaseVersionA,-1,vmBaseW,128
 ret
endp

; Load one version into the integrated Version Hub inspector without switching tabs away.
proc VersionHubSelect,rootW,idA
 cmp [busy],0
 jne .bad
 stdcall VsLoad,[rootW],[idA]
 test eax,eax
 jz .unavailable
 stdcall VersionPageUpdateContext
 stdcall VersionPageFillControls
 mov [vmActive],1
 mov [vmModsSwitchMode],0
 stdcall ModUpdateReset
 stdcall ModSwitchReset
 mov eax,1
 ret
.unavailable:
 mov [vmActive],0
.bad:
 xor eax,eax
 ret
endp

; Jump directly to the unified Version Hub with [idA] selected (e.g. from Home "Manage").
proc VersionPageOpen,rootW,idA
 cmp [busy],0
 jne .bad
 stdcall VersionHubSelect,[rootW],[idA]
 test eax,eax
 jz .unavailable
 mov [vmTab],0
 mov [versionTab],0
 mov [currentPage],1
 stdcall StartTransition
 stdcall SyncPage
 mov eax,1
 ret
.unavailable:
 mov [vmActive],0
 mov [versionTab],0
 mov [currentPage],1
 stdcall VersionStatusW,sVmUnavailable
 stdcall SyncPage
.bad:
 xor eax,eax
 ret
endp

proc OpenInstalledVersionPage
 stdcall VersionInstalledTarget
 test eax,eax
 jz .done
 stdcall VersionHubSelect,gameDir,vUiTarget
 test eax,eax
 jz .done
 stdcall HideVersionPageControls
 stdcall ShowVersionPageControls
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp

proc VersionPageRefresh
 cmp [vmActive],0
 je .done
 cmp [busy],0
 jne .done
 stdcall VsLoad,vmRootW,vmIdA
 test eax,eax
 jz .unavailable
 stdcall VersionPageUpdateContext
 stdcall VersionPageFillControls
 jmp .done
.unavailable:
 mov [vmActive],0
 stdcall VersionStatusW,sVmUnavailable
 stdcall SyncPage
.done:
 ret
endp

proc ShowVersionPageControls
 cmp [vmActive],0
 je .done
 cmp [vmTab],1
 je .loader
 cmp [vmTab],2
 je .mods
 cmp [vmTab],3
 je .settings
 ret
.loader:
 if defined OFFSET_LOADER_CHANGE
 stdcall VmLoaderShow
 end if
 ret
.mods:
 stdcall VmModsShow
 ret
.settings:
 invoke ShowWindow,[hVmName],SW_SHOW
 invoke ShowWindow,[hVmJava],SW_SHOW
 invoke ShowWindow,[hVmMemory],SW_SHOW
.done:
 ret
endp

proc VersionPageFinishUI
 stdcall VmModsFinishUI
 if defined OFFSET_LOADER_CHANGE
 stdcall VmLoaderFinish
 end if
 ret
endp

; Read UI drafts only on explicit save. A failed save restores the loaded model.
proc VersionPageSave uses ebx esi edi
 locals
  savedName rw 40
  savedJava rw 1024
  savedMemory dd ?
  savedIsolation dd ?
  parsed dd ?
 endl
 invoke GetWindowTextW,[hVmMemory],vmMemoryText,16
 cmp word [vmMemoryText],0
 jne .parseMem
 xor eax,eax
 jmp .memory
.parseMem:
 stdcall MemoryParseW,vmMemoryText
 test eax,eax
 jnz .nonzero
 cmp word [vmMemoryText],'0'
 jne .invalid
 cmp word [vmMemoryText+2],0
 jne .invalid
 jmp .memory
.nonzero:
 mov [parsed],eax
 stdcall MemoryValid,eax
 test eax,eax
 jz .invalid
 mov eax,[parsed]
.memory:
 mov [parsed],eax
 invoke lstrcpyW,addr savedName,vsNameW
 invoke lstrcpyW,addr savedJava,vsJavaW
 mov eax,[vsMemory]
 mov [savedMemory],eax
 mov eax,[vsIsolate]
 mov [savedIsolation],eax
 invoke GetWindowTextW,[hVmName],vsNameW,40
 invoke GetWindowTextW,[hVmJava],vsJavaW,1024
 mov eax,[parsed]
 mov [vsMemory],eax
 mov eax,[vmDraftIsolate]
 mov [vsIsolate],eax
 stdcall VsSave
 test eax,eax
 jz .restore
 stdcall VersionPageUpdateContext
 stdcall VersionPageFillControls
 stdcall VersionStatusW,sVmSaved
 mov eax,1
 ret
.restore:
 invoke lstrcpyW,vsNameW,addr savedName
 invoke lstrcpyW,vsJavaW,addr savedJava
 mov eax,[savedMemory]
 mov [vsMemory],eax
 mov eax,[savedIsolation]
 mov [vsIsolate],eax
.invalid:
 stdcall VersionStatusW,sVmInvalid
 xor eax,eax
 ret
endp

; Open a persisted version path, rejecting a substituted reparse directory.
proc VersionPageOpenFolder uses ebx,pathKind
 mov ebx,[pathKind]
 cmp ebx,5
 ja .done
 stdcall VsLoad,vmRootW,vmIdA
 test eax,eax
 jz .unavailable
 stdcall VersionPageUpdateContext
 mov eax,vmDataDirW
 cmp ebx,1
 jne .copy
 mov eax,vsProfileDirW
.copy:
 invoke lstrcpyW,vmTextW,eax
 cmp ebx,2
 jb .ensure
 invoke lstrcatW,vmTextW,dword [vmFolderSuffixes+ebx*4]
.ensure:
 stdcall VsDirectoryChain,vmTextW,1
 test eax,eax
 jz .unavailable
 stdcall EnsureDirectory,vmTextW
 test eax,eax
 jz .unavailable
 stdcall VsDirectoryChain,vmTextW,0
 test eax,eax
 jz .unavailable
 invoke ShellExecuteW,[hWnd],openVerb,vmTextW,0,0,SW_SHOWNORMAL
 ret
.unavailable:
 stdcall VersionStatusW,sVmUnavailable
.done:
 ret
endp

proc VersionPageCommand,wparam
 cmp [currentPage],1
 jne .done
 cmp [versionTab],0
 jne .done
 cmp [busy],0
 jne .done
 mov eax,[wparam]
 mov edx,eax
 shr edx,16
 and eax,0FFFFh
 cmp eax,306
 jne .rightControls
 cmp edx,LBN_SELCHANGE
 je .selInstalled
 cmp edx,LBN_DBLCLK
 jne .done
.selInstalled:
 stdcall OpenInstalledVersionPage
 ret
.rightControls:
 cmp [vmActive],0
 je .done
 if defined OFFSET_LOADER_CHANGE
 cmp [vmTab],1
 jne @f
 stdcall VmLoaderCommand,[wparam]
 ret
@@:
 end if
 cmp [vmTab],2
 jne .done
 stdcall VmModsCommand,[wparam]
.done:
 ret
endp

proc PaintVersionPage uses ebx,dc
 cmp [vmActive],0
 je .emptyState
 ; Sub-tab segmented bar inside right workspace (x=498, y=185, w=590, h=38, 4 tabs, slot 13)
 mov [segLabels],sVmOverview
 mov [segLabels+4],sLcTab
 mov [segLabels+8],sVmMods
 mov [segLabels+12],sVmSettings
 stdcall Segmented,498,185,590,38,4,13,segLabels,[vmTab],[fSmall]
 cmp [vmTab],1
 je .loader
 cmp [vmTab],2
 je .mods
 cmp [vmTab],3
 je .settings
 jmp .overview
.emptyState:
 stdcall Card,498,185,590,476,18
 stdcall CornerTicks,498,185,590,476,[themeCrossARGB]
 stdcall TextDraw,sVmNoInstalled,538,340,510,56,[fMedium],T_MUTED,DT_CENTER+DT_WORDBREAK,0
 stdcall Button,[dc],sVmDownloadNew,673,420,240,44,1
 ret
.loader:
 if defined OFFSET_LOADER_CHANGE
 stdcall VmLoaderPaint,[dc]
 end if
 ret
.mods:
 stdcall VmModsPaint,[dc]
 ret
.overview:
 ; Info Card (498, 232, 590, 148)
 stdcall Card,498,232,590,148,14
 stdcall Text,[dc],vmTitleW,518,242,418,28,[fTitle],C_INK
 stdcall Button,[dc],sVTrash,948,239,124,32,0
 stdcall Text,[dc],sVmBase,518,278,86,22,[fSmall],C_MUTED
 stdcall Text,[dc],vmBaseW,606,278,150,22,[fBodyStrong],C_INK
 stdcall Text,[dc],sVmLoader,766,278,70,22,[fSmall],C_MUTED
 mov eax,[vsLoaderKind]
 cmp eax,4
 jbe @f
 xor eax,eax
@@:
 stdcall Text,[dc],dword [vUiNames+eax*4],840,278,228,22,[fBodyStrong],C_INK
 stdcall Text,[dc],sVmDataDir,518,308,86,22,[fSmall],C_MUTED
 stdcall TextDraw,vmDataDirW,606,308,462,22,[fMonoSmall],T_SECOND,DT_LEFT+DT_PATH_ELLIPSIS,0
 stdcall Text,[dc],sVmMemory,518,338,86,22,[fSmall],C_MUTED
 mov eax,[vsMemory]
 test eax,eax
 jnz @f
 mov eax,[memoryMb]
@@:
 cinvoke wsprintfW,vmTextW,fmtRam,eax
 stdcall Text,[dc],vmTextW,606,338,112,22,[fBodyStrong],C_INK
 mov eax,vsJavaW
 cmp word [vsJavaW],0
 jne @f
 mov eax,javaPath
@@:
 stdcall TextDraw,eax,726,338,342,22,[fMonoSmall],T_MUTED,DT_LEFT+DT_PATH_ELLIPSIS,0
 ; Actions Card (498, 392, 590, 114)
 stdcall Card,498,392,590,114,14
 stdcall Button,[dc],sLaunch,518,406,178,40,1
 stdcall Button,[dc],sVmRepair,706,406,176,40,0
 stdcall Button,[dc],sPackExportTab,892,406,176,40,0
 stdcall Button,[dc],sLcTab,518,456,178,36,0
 stdcall Button,[dc],sVmMods,706,456,176,36,0
 stdcall Button,[dc],sVmSettings,892,456,176,36,0
 ; Quick Folders Card (498, 518, 590, 142)
 stdcall Card,498,518,590,142,14
 stdcall Text,[dc],sVmFolders,518,528,300,22,[fSmall],C_MUTED
 stdcall Button,[dc],sVmDataDir,518,556,178,38,0
 stdcall Button,[dc],sVmVersionDir,706,556,176,38,0
 stdcall Button,[dc],sVmModsDir,892,556,176,38,0
 stdcall Button,[dc],sVmSaves,518,606,178,38,0
 stdcall Button,[dc],sVmLogs,706,606,176,38,0
 stdcall Button,[dc],sVmResources,892,606,176,38,0
 ret
.settings:
 stdcall Card,498,232,590,372,14
 stdcall Text,[dc],sVmName,518,252,90,24,[fSmall],C_MUTED
 stdcall Field,612,246,454,36,[hVmName]
 stdcall Text,[dc],sVmJava,518,306,90,24,[fSmall],C_MUTED
 stdcall Field,612,300,290,36,[hVmJava]
 stdcall Button,[dc],sJavaDetect,910,300,74,36,0
 stdcall Button,[dc],sBrowse,992,300,74,36,0
 stdcall Text,[dc],sVmInherit,612,342,454,22,[fSmall],C_MUTED
 stdcall Text,[dc],sVmMemory,518,382,90,24,[fSmall],C_MUTED
 stdcall Field,612,376,160,36,[hVmMemory]
 cinvoke wsprintfW,vmTextW,sVmMemoryRange,[memoryLimitMb]
 stdcall Text,[dc],vmTextW,784,382,282,24,[fSmall],C_MUTED
 stdcall Text,[dc],sVmIsolation,518,438,90,24,[fSmall],C_MUTED
 xor eax,eax
 cmp [vmDraftIsolate],0
 setz al
 stdcall Button,[dc],sVmShared,612,432,140,38,eax
 xor eax,eax
 cmp [vmDraftIsolate],1
 setz al
 stdcall Button,[dc],sVmIsolated,764,432,140,38,eax
 stdcall TextDraw,sVmIsolationNote,518,484,548,60,[fSmall],T_MUTED,DT_LEFT+DT_WORDBREAK,0
 stdcall Button,[dc],sVmSave,498,616,200,42,1
 stdcall Button,[dc],sVTrash,714,616,180,42,0
 ret
endp

proc ClickVersionPage uses ebx,x,y
 cmp [vmActive],0
 je .emptyClick
 ; Sub-tab clicks (x=498..1088, y=185..223) remain usable while loading.
 cmp [y],185
 jb .done
 cmp [y],223
 ja .body
 cmp [x],498
 jb .done
 cmp [x],1088
 jae .done
 mov eax,[x]
 sub eax,498
 imul eax,4
 xor edx,edx
 mov ecx,590
 div ecx
 cmp eax,3
 ja .done
 cmp eax,[vmTab]
 je .done
 mov [vmTab],eax
 stdcall HideVersionPageControls
 stdcall ShowVersionPageControls
 invoke InvalidateRect,[hWnd],0,0
 ret
.emptyClick:
 cmp [y],420
 jb .done
 cmp [y],464
 ja .done
 cmp [x],673
 jb .done
 cmp [x],913
 ja .done
 mov [versionTab],1
 stdcall StartTransition
 stdcall SyncPage
 ret
.body:
 cmp [vmTab],2
 je .modsClick
 cmp [vmTab],0
 je .overviewBody
 cmp [busy],0
 jne .done
 if defined OFFSET_LOADER_CHANGE
 cmp [vmTab],1
 jne @f
 stdcall VmLoaderClick,[x],[y]
 ret
@@:
 end if
 cmp [vmTab],3
 je .settings
 jmp .done
.overviewBody:
 ; Top-right Delete Version button inside Overview Info Card (968..1072, 239..271)
 cmp [y],239
 jb .done
 cmp [y],271
 ja .ovActions
 cmp [busy],0
 jne .done
 cmp [x],948
 jb .done
 cmp [x],1072
 ja .done
 jmp .deleteVersion
.ovActions:
 ; Overview clicks: Actions card (y=406..492) & Quick Folders (y=556..644).
 ; Quick sub-tab navigation and folder shortcuts remain available while loading.
 cmp [y],406
 jb .done
 cmp [y],446
 jbe .primaryRow
 cmp [y],456
 jb .done
 cmp [y],492
 jbe .quickTabs
 cmp [busy],0
 je .ovFolders
 cmp [workerCallback],VmLoaderWorker
 je .done
.ovFolders:
 cmp [y],556
 jb .done
 cmp [y],594
 jbe .folderRow1
 cmp [y],606
 jb .done
 cmp [y],644
 ja .done
 ; Folder row 2: Saves(3), Logs(4), ResourcePacks(5)
 cmp [x],518
 jb .done
 cmp [x],696
 jbe .openSaves
 cmp [x],706
 jb .done
 cmp [x],882
 jbe .openLogs
 cmp [x],892
 jb .done
 cmp [x],1068
 ja .done
 stdcall VersionPageOpenFolder,5
 ret
.openSaves:
 stdcall VersionPageOpenFolder,3
 ret
.openLogs:
 stdcall VersionPageOpenFolder,4
 ret
.folderRow1:
 ; Folder row 1: Data(0), Version(1), Mods(2)
 cmp [x],518
 jb .done
 cmp [x],696
 jbe .openData
 cmp [x],706
 jb .done
 cmp [x],882
 jbe .openVerDir
 cmp [x],892
 jb .done
 cmp [x],1068
 ja .done
 stdcall VersionPageOpenFolder,2
 ret
.openData:
 stdcall VersionPageOpenFolder,0
 ret
.openVerDir:
 stdcall VersionPageOpenFolder,1
 ret
.primaryRow:
 cmp [busy],0
 jne .done
 cmp [x],518
 jb .done
 cmp [x],696
 jbe .launch
 cmp [x],706
 jb .done
 cmp [x],882
 jbe .repair
 cmp [x],892
 jb .done
 cmp [x],1068
 ja .done
 stdcall PackExportUiOpen,vmRootW,vmIdA
 ret
.launch:
 stdcall VersionPageLaunch
 ret
.repair:
 stdcall VersionPageRepair
 ret
.quickTabs:
 cmp [x],518
 jb .done
 cmp [x],696
 jbe .goLoader
 cmp [x],706
 jb .done
 cmp [x],882
 jbe .goMods
 cmp [x],892
 jb .done
 cmp [x],1068
 ja .done
 mov [vmTab],3
 jmp .switchSub
.goLoader:
 mov [vmTab],1
 jmp .switchSub
.goMods:
 mov [vmTab],2
.switchSub:
 stdcall HideVersionPageControls
 stdcall ShowVersionPageControls
 invoke InvalidateRect,[hWnd],0,0
 ret
.modsClick:
 stdcall VmModsClick,[x],[y]
 ret
.settings:
 ; Java Detect (910..984, 300..336) / Browse (992..1066, 300..336)
 cmp [y],300
 jb .done
 cmp [y],336
 ja .isoCheck
 cmp [x],910
 jb .done
 cmp [x],984
 jbe .vmJavaDetect
 cmp [x],992
 jb .done
 cmp [x],1066
 ja .done
 stdcall BrowseJavaTo,[hVmJava]
 ret
.vmJavaDetect:
 stdcall JavaDetectTo,[hVmJava],984,340
 ret
.isoCheck:
 cmp [y],432
 jb .saveCheck
 cmp [y],470
 ja .saveCheck
 cmp [x],612
 jb .done
 cmp [x],752
 jbe .shared
 cmp [x],764
 jb .done
 cmp [x],904
 ja .done
 mov [vmDraftIsolate],1
 jmp .redraw
.shared:
 mov [vmDraftIsolate],0
 jmp .redraw
.saveCheck:
 cmp [y],616
 jb .done
 cmp [y],658
 ja .done
 cmp [x],498
 jb .done
 cmp [x],698
 jbe .doSave
 cmp [x],714
 jb .done
 cmp [x],894
 ja .done
.deleteVersion:
 invoke MultiByteToWideChar,65001,0,vmIdA,-1,vmTextW,128
 test eax,eax
 jz .done
 stdcall VersionRequestRemoval,vmRootW,vmTextW
 ret
.doSave:
 stdcall VersionPageSave
 ret
.redraw:
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp
