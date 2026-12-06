; Per-version local mod manager inside the unified Version Hub (x=498..1088, y=232..660).
; Supports Prism-style batch update check, update all, and mod version upgrade/downgrade.
section '.vmodd' data readable writeable
hVmModsList      dd 0
hVmModSwitch     dd 0
vmModsAction     dd 0
vmModsSelected   dd -1
vmModsSwitchMode dd 0
vmModsWorkerRootW rw 2048
vmModsBaseA      rb 128
vmModsLoaderA    rb 16
vmModsWide       rw 2048

section '.vmodc' code readable executable
 nop

proc CreateVmModsControls
 stdcall NewControl,listClass,LBS_NOTIFY+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,621,514,274,558,266
 mov [hVmModsList],eax
 stdcall NewControl,listClass,LBS_NOTIFY+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,622,514,274,558,266
 mov [hVmModSwitch],eax
 ret
endp

proc VmModsHide
 invoke ShowWindow,[hVmModsList],SW_HIDE
 invoke ShowWindow,[hVmModSwitch],SW_HIDE
 ret
endp

proc VmModsEnable,enabled
 invoke EnableWindow,[hVmModsList],[enabled]
 invoke EnableWindow,[hVmModSwitch],[enabled]
 ret
endp

; Resolve selected instance's MC version & loader string into vmModsBaseA / vmModsLoaderA.
proc VmModsResolveFilter
 invoke lstrcpyA,vmModsBaseA,vsBaseVersionA
 mov byte [vmModsLoaderA],0
 mov eax,[vsLoaderKind]
 cmp eax,1
 jb .done
 cmp eax,4
 ja .done
 dec eax
 invoke lstrcpyA,vmModsLoaderA,dword [modLoaderNames+eax*4]
.done:
 ret
endp

proc VmModsFillList uses ebx esi
 invoke SendMessageW,[hVmModsList],LB_RESETCONTENT,0,0
 mov [vmModsSelected],-1
 xor esi,esi
.loop:
 cmp esi,[modLocalCount]
 jae .done
 stdcall ModFormatLocalRow,esi
 invoke SendMessageW,[hVmModsList],LB_ADDSTRING,0,modUiText
 inc esi
 jmp .loop
.done:
 ret
endp

proc VmModsRefresh
 mov [vmModsSwitchMode],0
 stdcall ModUpdateReset
 mov [modLocalCount],0
 stdcall ModsSetDataRoot,vmDataDirW
 test eax,eax
 jz .clear
 stdcall ModsScan
 stdcall VmModsFillList
.clear:
 stdcall ModsSetDataRoot,0
 ret
endp

proc VmModsShow
 cmp [vmModsSwitchMode],0
 jne .showSwitch
 cmp [busy],0
 jne .showList
 cmp [muCheckedCount],0
 jne .showList
 stdcall VmModsRefresh
.showList:
 invoke ShowWindow,[hVmModSwitch],SW_HIDE
 invoke ShowWindow,[hVmModsList],SW_SHOW
 ret
.showSwitch:
 invoke ShowWindow,[hVmModsList],SW_HIDE
 invoke ShowWindow,[hVmModSwitch],SW_SHOW
 ret
endp

proc VmModsPaint,dc
 stdcall Card,498,232,590,372,14
 cmp [vmModsSwitchMode],0
 jne .switchView
 cinvoke wsprintfW,vmModsWide,modLocalFormat,[modLocalCount]
 stdcall Text,[dc],vmModsWide,516,242,550,24,[fBodyStrong],C_INK
 stdcall LineA,514,546,1072,546,A_DIVIDER,10
 mov eax,sModCheckUpd
 cmp [busy],0
 je @f
 cmp [workerCallback],VmModsWorker
 jne @f
 mov eax,sModCancel
@@:
 stdcall Button,[dc],eax,514,556,132,36,1
 stdcall Button,[dc],sModUpdAll,656,556,132,36,0
 stdcall Button,[dc],sModSwitchVer,798,556,132,36,0
 stdcall Button,[dc],sModToggle,940,556,132,36,0
 jmp .bottomRow
.switchView:
 stdcall Text,[dc],sModSwitchVer,516,242,390,24,[fBodyStrong],C_INK
 mov eax,sModAllMc
 cmp [muSwitchAllMc],0
 je @f
 mov eax,sModCurMc
@@:
 stdcall Button,[dc],eax,924,238,148,30,0
 stdcall LineA,514,546,1072,546,A_DIVIDER,10
 mov eax,sModSwitchApply
 cmp [busy],0
 je @f
 cmp [workerCallback],VmModsWorker
 jne @f
 mov eax,sModCancel
@@:
 stdcall Button,[dc],eax,514,556,272,36,1
 stdcall Button,[dc],sModSwitchBack,798,556,274,36,0
.bottomRow:
 stdcall Button,[dc],sModTrash,498,616,136,42,0
 stdcall Button,[dc],sModRescan,644,616,112,42,0
 stdcall Button,[dc],sModOpenFolder,766,616,146,42,0
 stdcall Button,[dc],sModDiscover,922,616,166,42,1
 ret
endp

proc VmModsCommand,wparam
 cmp [currentPage],1
 jne .done
 cmp [versionTab],0
 jne .done
 cmp [vmActive],0
 je .done
 cmp [vmTab],2
 jne .done
 cmp [busy],0
 jne .done
 mov eax,[wparam]
 mov edx,eax
 shr edx,16
 and eax,0FFFFh
 cmp eax,621
 je .listSel
 cmp eax,622
 je .switchSel
 jmp .done
.listSel:
 cmp edx,LBN_SELCHANGE
 jne .done
 invoke SendMessageW,[hVmModsList],LB_GETCURSEL,0,0
 cmp eax,[modLocalCount]
 jae .done
 mov [vmModsSelected],eax
 jmp .done
.switchSel:
 cmp edx,LBN_SELCHANGE
 jne .done
 invoke SendMessageW,[hVmModSwitch],LB_GETCURSEL,0,0
 cmp eax,[muSwitchCount]
 jae .done
 mov [muSwitchSel],eax
.done:
 ret
endp

proc VmModsWorker uses ebx,param
 stdcall ModsSetDataRoot,vmModsWorkerRootW
 test eax,eax
 jz .finish
 mov ebx,[vmModsAction]
 cmp ebx,1
 je .toggle
 cmp ebx,2
 je .trash
 cmp ebx,3
 je .checkUpd
 cmp ebx,4
 je .updAll
 cmp ebx,5
 je .fetchSwitch
 cmp ebx,6
 je .applySwitch
 jmp .finish
.toggle:
 stdcall ModsToggle,[vmModsSelected]
 jmp .finish
.trash:
 stdcall ModsTrash,[vmModsSelected]
 jmp .finish
.checkUpd:
 stdcall ModCheckUpdates,vmModsBaseA,vmModsLoaderA
 jmp .finish
.updAll:
 stdcall ModApplyAllUpdates
 jmp .finish
.fetchSwitch:
 stdcall ModFetchLocalVersions,[vmModsSelected],vmModsBaseA,vmModsLoaderA,[muSwitchAllMc]
 jmp .finish
.applySwitch:
 stdcall ModApplySwitch,[muSwitchSel]
.finish:
 stdcall ModsSetDataRoot,0
 invoke PostMessageW,[hWnd],WM_FINISHED,0,0
 ret
endp

proc VmModsFinishUI uses ebx
 mov ebx,[vmModsAction]
 cmp ebx,0
 je .done
 mov [vmModsAction],0
 stdcall ModsSetDataRoot,0
 cmp [vmActive],0
 je .done
 cmp [vmTab],2
 jne .done
 cmp ebx,3
 je .checked
 cmp ebx,5
 je .switchLoaded
 mov [vmModsSwitchMode],0
 stdcall ModSwitchReset
 stdcall VmModsRefresh
 jmp .show
.checked:
 stdcall VmModsFillList
 jmp .show
.switchLoaded:
 cmp [muSwitchCount],0
 je .switchEmpty
 mov [vmModsSwitchMode],1
 stdcall RefreshModSwitchList,[hVmModSwitch]
 jmp .show
.switchEmpty:
 cmp [vmModsSwitchMode],0
 je .show
 stdcall RefreshModSwitchList,[hVmModSwitch]
.show:
 stdcall VmModsShow
.done:
 ret
endp

proc VmModsClick,x,y
 cmp [busy],0
 jne .busyCheck
 cmp [vmModsSwitchMode],0
 jne .switchClick
 ; Inner action row y=556..592
 cmp [y],556
 jb .done
 cmp [y],592
 ja .bottomRow
 cmp [x],514
 jb .done
 cmp [x],646
 jbe .checkUpd
 cmp [x],656
 jb .done
 cmp [x],788
 jbe .updAll
 cmp [x],798
 jb .done
 cmp [x],930
 jbe .switchVer
 cmp [x],940
 jb .done
 cmp [x],1072
 ja .done
 mov [vmModsAction],1
 jmp .startSelected
.busyCheck:
 ; Bottom navigation/folder buttons remain usable when non-conflicting workers run.
 cmp [y],616
 jb .busyCancelBtn
 cmp [y],658
 ja .done
 cmp [x],922
 jb .busyFolderBtn
 cmp [x],1088
 ja .done
 stdcall GoPage,4
 ret
.busyFolderBtn:
 cmp [x],766
 jb .done
 cmp [x],912
 ja .done
 cmp [workerCallback],VmModsWorker
 je .done
 cmp [workerCallback],VmLoaderWorker
 je .done
 jmp .openFolder
.busyCancelBtn:
 cmp [workerCallback],VmModsWorker
 jne .done
 cmp [y],556
 jb .done
 cmp [y],592
 ja .done
 cmp [x],514
 jb .done
 mov eax,646
 cmp [vmModsSwitchMode],0
 je @f
 mov eax,786
@@:
 cmp [x],eax
 ja .done
 mov [modCancel],1
 ret
.checkUpd:
 stdcall VmModsResolveFilter
 mov [vmModsAction],3
 jmp .startWorker
.updAll:
 mov [vmModsAction],4
 jmp .startWorker
.switchVer:
 mov eax,[vmModsSelected]
 cmp eax,[modLocalCount]
 jae .done
 stdcall VmModsResolveFilter
 mov [muSwitchAllMc],0
 mov [vmModsAction],5
 jmp .startWorker
.switchClick:
 ; All-MC toggle (924, 238, 148, 30)
 cmp [y],238
 jb .done
 cmp [y],268
 ja .switchActions
 cmp [x],924
 jb .done
 cmp [x],1072
 ja .done
 xor [muSwitchAllMc],1
 mov eax,[muSwitchLocal]
 mov [vmModsSelected],eax
 stdcall VmModsResolveFilter
 mov [vmModsAction],5
 jmp .startWorker
.switchActions:
 cmp [y],556
 jb .done
 cmp [y],592
 ja .bottomRow
 cmp [x],514
 jb .done
 cmp [x],786
 jbe .applySwitch
 cmp [x],798
 jb .done
 cmp [x],1072
 ja .done
 mov [vmModsSwitchMode],0
 stdcall VmModsShow
 invoke InvalidateRect,[hWnd],0,0
 ret
.applySwitch:
 mov eax,[muSwitchSel]
 cmp eax,[muSwitchCount]
 jae .done
 mov [vmModsAction],6
 jmp .startWorker
.bottomRow:
 cmp [y],616
 jb .done
 cmp [y],658
 ja .done
 cmp [x],498
 jb .done
 cmp [x],634
 jbe .trash
 cmp [x],644
 jb .done
 cmp [x],756
 jbe .scan
 cmp [x],766
 jb .done
 cmp [x],912
 jbe .openFolder
 cmp [x],922
 jb .done
 cmp [x],1088
 ja .done
 stdcall VersionPageBrowseMods
 ret
.scan:
 stdcall VmModsRefresh
 stdcall VmModsShow
 invoke InvalidateRect,[hWnd],0,0
 ret
.openFolder:
 stdcall ModsSetDataRoot,vmDataDirW
 test eax,eax
 jz .clearRoot
 stdcall ModsDataRoot,vmModsWide,2048
 test eax,eax
 jz .clearRoot
 invoke lstrcatW,vmModsWide,mlModsSuffix
 stdcall EnsureDirectory,vmModsWide
 test eax,eax
 jz .clearRoot
 invoke ShellExecuteW,[hWnd],openVerb,vmModsWide,0,0,SW_SHOWNORMAL
.clearRoot:
 stdcall ModsSetDataRoot,0
 ret
.trash:
 mov eax,[vmModsSelected]
 cmp eax,[modLocalCount]
 jae .done
 invoke MessageBoxW,[hWnd],sModTrashQuestion,sModTrash,MB_YESNO+MB_ICONQUESTION+MB_DEFBUTTON2
 cmp eax,IDYES
 jne .done
 mov [vmModsAction],2
.startSelected:
 mov eax,[vmModsSelected]
 cmp eax,[modLocalCount]
 jae .reset
.startWorker:
 invoke lstrcpyW,vmModsWorkerRootW,vmDataDirW
 stdcall StartWorker,VmModsWorker
 cmp [busy],0
 jne .done
.reset:
 mov [vmModsAction],0
.done:
 ret
endp
