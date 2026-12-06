; Prism-Launcher style Game + Loader Version Upgrade/Downgrade workspace panel.
; Lives inside the unified Version Hub right panel (x=498..1088, y=232..660).
section '.lcuid' data readable writeable
hVmLoaderList       dd 0
hVmLcFilter         dd 0
hVmLcBase           dd 0
hVmLcKind           dd 0
vmLoaderAction      dd 0
vmLoaderContextReady dd 0
vmLoaderCount       dd 0
vmLoaderSelected    dd -1
vmLoaderKind        dd 0
vmLoaderTargetKind  dd 0
vmLoaderBackup      dd 0
vmLoaderResult      dd 0
vmLoaderAutoFetched dd 0
vmLcMcCount         dd 0
vmLoaderRootW       rw 1024
vmLoaderIdA         rb 128
vmLoaderBaseA       rb 128
vmLoaderTargetBaseA rb 128
vmLoaderCurrentA    rb 128
vmLoaderTargetA     rb 128
vmLoaderWorkerRootW rw 1024
vmLoaderWorkerIdA   rb 128
vmLoaderWorkerBaseA rb 128
vmLoaderWorkerKind  dd 0
vmLoaderBaseW       rw 128
vmLoaderCurrentW    rw 128
vmLoaderTextW       rw 256
vmLcMcMap           rd VC_CAPACITY
vmLoaderRows        rb 128*VL_CAPACITY

section '.lcuic' code readable executable
 nop

proc VmLoaderCreate uses esi
 stdcall NewControl,comboClass,CBS_DROPDOWNLIST+WS_VSCROLL,642,622,318,106,150
 mov [hVmLcFilter],eax
 invoke SendMessageW,eax,CB_ADDSTRING,0,sVRelease
 invoke SendMessageW,[hVmLcFilter],CB_ADDSTRING,0,sVSnapshot
 invoke SendMessageW,[hVmLcFilter],CB_ADDSTRING,0,sVAll
 invoke SendMessageW,[hVmLcFilter],CB_SETCURSEL,0,0
 stdcall NewControl,comboClass,CBS_DROPDOWNLIST+WS_VSCROLL,643,736,318,228,240
 mov [hVmLcBase],eax
 stdcall NewControl,comboClass,CBS_DROPDOWNLIST+WS_VSCROLL,644,622,362,210,180
 mov [hVmLcKind],eax
 xor esi,esi
.kinds:
 invoke SendMessageW,[hVmLcKind],CB_ADDSTRING,0,dword [vUiNames+esi*4]
 inc esi
 cmp esi,5
 jb .kinds
 invoke SendMessageW,[hVmLcKind],CB_SETCURSEL,0,0
 stdcall NewControl,listClass,LBS_NOTIFY+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,641,518,428,550,162
 mov [hVmLoaderList],eax
 ret
endp

proc VmLoaderHide
 invoke ShowWindow,[hVmLcFilter],SW_HIDE
 invoke ShowWindow,[hVmLcBase],SW_HIDE
 invoke ShowWindow,[hVmLcKind],SW_HIDE
 invoke ShowWindow,[hVmLoaderList],SW_HIDE
 ret
endp

proc VmLoaderEnable,enabled
 invoke EnableWindow,[hVmLcFilter],[enabled]
 invoke EnableWindow,[hVmLcBase],[enabled]
 invoke EnableWindow,[hVmLcKind],[enabled]
 invoke EnableWindow,[hVmLoaderList],[enabled]
 ret
endp

; Populate target MC version combobox from versionRecords, keeping targetBase selected.
proc VmLcFillMcCombo uses ebx esi edi
 local filter:DWORD,foundIdx:DWORD
 invoke SendMessageW,[hVmLcFilter],CB_GETCURSEL,0,0
 cmp eax,2
 jbe @f
 xor eax,eax
@@:
 mov [filter],eax
 invoke SendMessageW,[hVmLcBase],WM_SETREDRAW,0,0
 invoke SendMessageW,[hVmLcBase],CB_RESETCONTENT,0,0
 mov [vmLcMcCount],0
 mov [foundIdx],-1
 xor esi,esi
.loop:
 cmp esi,[versionCount]
 jae .afterCatalog
 imul ebx,esi,VC_SIZE
 add ebx,versionRecords
 cmp [filter],2
 je .add
 mov eax,[filter]
 cmp eax,[ebx+VC_TYPE]
 jne .next
.add:
 invoke MultiByteToWideChar,65001,0,ebx,-1,vmLoaderTextW,256
 test eax,eax
 jz .next
 invoke SendMessageW,[hVmLcBase],CB_ADDSTRING,0,vmLoaderTextW
 mov edx,[vmLcMcCount]
 mov [vmLcMcMap+edx*4],esi
 invoke lstrcmpA,ebx,vmLoaderTargetBaseA
 test eax,eax
 jnz .incCnt
 mov eax,[vmLcMcCount]
 mov [foundIdx],eax
.incCnt:
 inc [vmLcMcCount]
.next:
 inc esi
 jmp .loop
.afterCatalog:
 ; Always ensure the current target base version is present even if catalog isn't fetched yet.
 cmp [foundIdx],-1
 jne .select
 cmp byte [vmLoaderTargetBaseA],0
 je .selectFirst
 invoke MultiByteToWideChar,65001,0,vmLoaderTargetBaseA,-1,vmLoaderTextW,256
 invoke SendMessageW,[hVmLcBase],CB_INSERTSTRING,0,vmLoaderTextW
 mov [foundIdx],0
 ; Shift map or mark -1 at index 0
 jmp .select
.selectFirst:
 cmp [vmLcMcCount],0
 je .finish
 mov [foundIdx],0
.select:
 invoke SendMessageW,[hVmLcBase],CB_SETCURSEL,[foundIdx],0
.finish:
 invoke SendMessageW,[hVmLcBase],WM_SETREDRAW,1,0
 invoke InvalidateRect,[hVmLcBase],0,1
 ret
endp

proc VmLoaderOpen
 cmp [busy],0
 jne .done
 invoke lstrcmpiW,vmLoaderRootW,vmRootW
 test eax,eax
 jnz .changed
 invoke lstrcmpA,vmLoaderIdA,vmIdA
 test eax,eax
 jz .context
.changed:
 mov [vmLoaderCount],0
 mov [vmLoaderSelected],-1
 mov [vmLoaderAutoFetched],0
 invoke SendMessageW,[hVmLoaderList],LB_RESETCONTENT,0,0
 invoke lstrcpyW,vmLoaderRootW,vmRootW
 invoke lstrcpyA,vmLoaderIdA,vmIdA
 mov byte [vmLoaderTargetBaseA],0
 mov [vmLoaderTargetKind],-1
.context:
 mov [vmLoaderContextReady],0
 mov [vmLoaderBackup],0
 mov byte [vmLoaderCurrentA],0
 mov word [vmLoaderBaseW],0
 mov word [vmLoaderCurrentW],0
 stdcall LoaderChangeLoad,vmLoaderRootW,vmLoaderIdA
 test eax,eax
 jz .done
 mov [vmLoaderContextReady],1
 mov eax,[lcKind]
 mov [vmLoaderKind],eax
 mov eax,[lcBackupReady]
 mov [vmLoaderBackup],eax
 invoke lstrcpyA,vmLoaderBaseA,lcBaseA
 invoke lstrcpyA,vmLoaderCurrentA,lcVersionA
 invoke MultiByteToWideChar,65001,8,vmLoaderBaseA,-1,vmLoaderBaseW,128
 invoke MultiByteToWideChar,65001,8,vmLoaderCurrentA,-1,vmLoaderCurrentW,128
 cmp byte [vmLoaderTargetBaseA],0
 jne .chkKindInit
 invoke lstrcpyA,vmLoaderTargetBaseA,vmLoaderBaseA
.chkKindInit:
 cmp [vmLoaderTargetKind],-1
 jne .syncCombos
 mov eax,[vmLoaderKind]
 mov [vmLoaderTargetKind],eax
.syncCombos:
 invoke SendMessageW,[hVmLcKind],CB_SETCURSEL,[vmLoaderTargetKind],0
 stdcall VmLcFillMcCombo
.done:
 ret
endp

proc VmLoaderShow
 stdcall VmLoaderOpen
 cmp [vmLoaderContextReady],1
 jne .done
 invoke ShowWindow,[hVmLcFilter],SW_SHOW
 invoke ShowWindow,[hVmLcBase],SW_SHOW
 invoke ShowWindow,[hVmLcKind],SW_SHOW
 cmp [vmLoaderTargetKind],0
 je .chkCatalog
 invoke ShowWindow,[hVmLoaderList],SW_SHOW
.chkCatalog:
 cmp [busy],0
 jne .done
 cmp [versionCatalogReady],0
 jne .chkAutoLoader
 stdcall VmLoaderStart,4
 ret
.chkAutoLoader:
 cmp [vmLoaderTargetKind],0
 je .done
 cmp [vmLoaderAutoFetched],0
 jne .done
 mov [vmLoaderAutoFetched],1
 stdcall VmLoaderStart,1
.done:
 ret
endp

proc VmLoaderFill uses ebx esi
 mov [vmLoaderCount],0
 mov [vmLoaderSelected],-1
 invoke SendMessageW,[hVmLoaderList],LB_RESETCONTENT,0,0
 xor esi,esi
.row:
 cmp esi,[loaderVersionCount]
 jae .done
 cmp esi,VL_CAPACITY
 jae .done
 imul ebx,esi,VL_SIZE
 add ebx,loaderVersions
 mov eax,esi
 shl eax,7
 add eax,vmLoaderRows
 invoke lstrcpyA,eax,ebx
 invoke MultiByteToWideChar,65001,8,ebx,-1,vmLoaderTextW,256
 invoke SendMessageW,[hVmLoaderList],LB_ADDSTRING,0,vmLoaderTextW
 cmp eax,LB_ERR
 je .done
 cmp eax,LB_ERRSPACE
 je .done
 inc [vmLoaderCount]
 inc esi
 jmp .row
.done:
 cmp [vmLoaderCount],0
 je .paint
 mov [vmLoaderSelected],0
 invoke SendMessageW,[hVmLoaderList],LB_SETCURSEL,0,0
.paint:
 invoke InvalidateRect,[hWnd],0,0
 ret
endp

; Determine dynamic action button label and whether action is enabled.
; Returns EAX = wide string pointer, EDX = 1 if applicable change, 0 if no-op/incomplete.
proc VmLoaderLabel uses ebx
 mov eax,sLcApply
 xor edx,edx
 cmp [vmLoaderContextReady],1
 jne .done
 cmp byte [vmLoaderTargetBaseA],0
 je .done
 ; If target kind != 0, require a selected loader version.
 cmp [vmLoaderTargetKind],0
 je .checkBaseDiff
 mov ecx,[vmLoaderSelected]
 cmp ecx,[vmLoaderCount]
 jae .done
.checkBaseDiff:
 ; Compare target MC version vs current MC version first!
 stdcall LdCompare,vmLoaderTargetBaseA,vmLoaderBaseA
 test eax,eax
 jg .mcUpgrade
 jl .mcDowngrade
 ; Same MC version: compare loader kind.
 mov ecx,[vmLoaderTargetKind]
 cmp ecx,[vmLoaderKind]
 jne .kindChanged
 cmp ecx,0
 je .alreadyInstalled
 ; Same MC, same loader kind (!=0): compare loader version!
 mov ecx,[vmLoaderSelected]
 shl ecx,7
 add ecx,vmLoaderRows
 stdcall LdCompare,ecx,vmLoaderCurrentA
 test eax,eax
 jz .alreadyInstalled
 jg .ldUpgrade
 mov eax,sLcDowngrade
 mov edx,1
 ret
.ldUpgrade:
 mov eax,sLcUpgrade
 mov edx,1
 ret
.kindChanged:
 cmp [vmLoaderTargetKind],0
 je .toVanilla
 cmp [vmLoaderKind],0
 je .installLoader
 mov eax,sLcApply
 mov edx,1
 ret
.toVanilla:
 mov eax,sLcToVanilla
 mov edx,1
 ret
.installLoader:
 mov eax,sLcInstallLoader
 mov edx,1
 ret
.mcUpgrade:
 mov eax,sLcUpgrade
 mov edx,1
 ret
.mcDowngrade:
 mov eax,sLcDowngrade
 mov edx,1
 ret
.alreadyInstalled:
 mov eax,sLcInstalled
 xor edx,edx
.done:
 ret
endp

proc VmLoaderPaint uses ebx,dc
 ; Current configuration card (498, 232, 590, 66)
 stdcall Card,498,232,590,66,14
 stdcall Text,[dc],sVmBase,518,242,96,22,[fSmall],C_MUTED
 mov eax,vmLoaderBaseW
 cmp [vmLoaderContextReady],1
 je @f
 mov eax,vmBaseW
@@:
 stdcall Text,[dc],eax,618,242,140,22,[fBodyStrong],C_INK
 stdcall Text,[dc],sVmLoader,770,242,72,22,[fSmall],C_MUTED
 mov eax,[vsLoaderKind]
 cmp [vmLoaderContextReady],1
 jne @f
 mov eax,[vmLoaderKind]
@@:
 cmp eax,4
 jbe @f
 xor eax,eax
@@:
 stdcall Text,[dc],dword [vUiNames+eax*4],844,242,88,22,[fBodyStrong],C_INK
 stdcall Text,[dc],vmLoaderCurrentW,934,242,142,22,[fSmall],C_MUTED
 invoke MultiByteToWideChar,65001,0,vmIdA,-1,vmLoaderTextW,256
 stdcall TextDraw,vmLoaderTextW,518,268,548,20,[fMonoSmall],T_MUTED,DT_LEFT,0
 ; Target configuration card (498, 308, 590, 296)
 stdcall Card,498,308,590,296,14
 cmp [vmLoaderContextReady],1
 jne .unsupported
 stdcall Text,[dc],sLcMcTarget,518,322,100,24,[fSmall],C_MUTED
 stdcall Button,[dc],sRefresh,972,316,96,30,0
 stdcall Text,[dc],sLcKindTarget,518,366,100,24,[fSmall],C_MUTED
 cmp [vmLoaderTargetKind],0
 je .vanillaHint
 stdcall Button,[dc],sLcRefresh,844,360,224,30,0
 stdcall Text,[dc],sVLoaderVersion,518,402,300,22,[fSmall],C_MUTED
 cmp [vmLoaderCount],0
 jne .buttons
 stdcall Text,[dc],sLcEmpty,526,456,520,30,[fBody],C_MUTED
 jmp .buttons
.vanillaHint:
 stdcall TextDraw,sLcVanillaHint,518,430,548,60,[fBody],T_MUTED,DT_LEFT+DT_WORDBREAK,0
 jmp .buttons
.unsupported:
 stdcall TextDraw,sLcUnsupported,518,360,548,60,[fBody],T_MUTED,DT_LEFT+DT_WORDBREAK,0
.buttons:
 stdcall VmLoaderLabel
 stdcall VmLoaderButton,[dc],eax,498,616,286,42,edx,1
 stdcall VmLoaderButton,[dc],sLcRestore,798,616,290,42,[vmLoaderBackup],0
 ret
endp

proc VmLoaderButton,dc,str,x,y,w,h,enabled,primary
 cmp [enabled],1
 jne .disabled
 cmp [busy],0
 jne .disabled
 stdcall Button,[dc],[str],[x],[y],[w],[h],[primary]
 ret
.disabled:
 stdcall FillRR,[x],[y],[w],[h],14,A_SECOND
 stdcall TextC,[dc],[str],[x],[y],[w],[h],[fMedium],C_MUTED
 ret
endp

proc VmLoaderCommand,wparam
 cmp [currentPage],1
 jne .done
 cmp [versionTab],0
 jne .done
 cmp [vmActive],1
 jne .done
 cmp [vmTab],1
 jne .done
 cmp [busy],0
 jne .done
 mov eax,[wparam]
 mov edx,eax
 shr edx,16
 and eax,0FFFFh
 cmp eax,641
 je .listSel
 cmp eax,642
 je .filterSel
 cmp eax,643
 je .baseSel
 cmp eax,644
 je .kindSel
 jmp .done
.filterSel:
 cmp edx,CBN_SELCHANGE
 jne .done
 stdcall VmLcFillMcCombo
 jmp .done
.baseSel:
 cmp edx,CBN_SELCHANGE
 jne .done
 invoke SendMessageW,[hVmLcBase],CB_GETCURSEL,0,0
 cmp eax,CB_ERR
 je .done
 invoke SendMessageW,[hVmLcBase],CB_GETLBTEXT,eax,vmLoaderTextW
 invoke WideCharToMultiByte,65001,0,vmLoaderTextW,-1,vmLoaderTargetBaseA,128,0,0
 mov [vmLoaderCount],0
 mov [vmLoaderSelected],-1
 mov [vmLoaderAutoFetched],1
 invoke SendMessageW,[hVmLoaderList],LB_RESETCONTENT,0,0
 cmp [vmLoaderTargetKind],0
 je .repaint
 stdcall VmLoaderStart,1
 jmp .done
.kindSel:
 cmp edx,CBN_SELCHANGE
 jne .done
 invoke SendMessageW,[hVmLcKind],CB_GETCURSEL,0,0
 cmp eax,4
 ja .done
 mov [vmLoaderTargetKind],eax
 mov [vmLoaderCount],0
 mov [vmLoaderSelected],-1
 mov [vmLoaderAutoFetched],1
 invoke SendMessageW,[hVmLoaderList],LB_RESETCONTENT,0,0
 cmp eax,0
 je .hideList
 invoke ShowWindow,[hVmLoaderList],SW_SHOW
 stdcall VmLoaderStart,1
 jmp .done
.hideList:
 invoke ShowWindow,[hVmLoaderList],SW_HIDE
 jmp .repaint
.listSel:
 cmp edx,LBN_SELCHANGE
 je .select
 cmp edx,LBN_DBLCLK
 jne .done
.select:
 invoke SendMessageW,[hVmLoaderList],LB_GETCURSEL,0,0
 cmp eax,[vmLoaderCount]
 jae .done
 mov [vmLoaderSelected],eax
.repaint:
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp

proc VmLoaderStart,action
 cmp [busy],0
 jne .done
 cmp [action],4
 je .go
 cmp [vmLoaderContextReady],1
 jne .done
.go:
 mov eax,[action]
 mov [vmLoaderAction],eax
 mov [vmLoaderResult],0
 invoke lstrcpyW,vmLoaderWorkerRootW,vmLoaderRootW
 invoke lstrcpyA,vmLoaderWorkerIdA,vmLoaderIdA
 invoke lstrcpyA,vmLoaderWorkerBaseA,vmLoaderTargetBaseA
 mov eax,[vmLoaderTargetKind]
 mov [vmLoaderWorkerKind],eax
 stdcall StartWorker,VmLoaderWorker
 cmp [busy],0
 jne .done
 mov [vmLoaderAction],0
.done:
 ret
endp

proc VmLoaderClick,x,y
 cmp [busy],0
 jne .done
 ; Refresh MC catalog button (972, 316, 96, 30)
 cmp [y],316
 jb .done
 cmp [y],346
 ja .chkRefreshLoaders
 cmp [x],972
 jb .done
 cmp [x],1068
 ja .done
 stdcall VmLoaderStart,4
 ret
.chkRefreshLoaders:
 ; Refresh loader versions button (844, 360, 224, 30)
 cmp [y],360
 jb .done
 cmp [y],390
 ja .bottomBtns
 cmp [vmLoaderTargetKind],0
 je .done
 cmp [x],844
 jb .done
 cmp [x],1068
 ja .done
 stdcall VmLoaderStart,1
 ret
.bottomBtns:
 cmp [y],616
 jb .done
 cmp [y],658
 ja .done
 cmp [x],498
 jb .done
 cmp [x],784
 jbe .apply
 cmp [x],798
 jb .done
 cmp [x],1088
 ja .done
 cmp [vmLoaderBackup],1
 jne .done
 stdcall VmLoaderStart,3
 ret
.apply:
 stdcall VmLoaderLabel
 test edx,edx
 jz .done
 mov byte [vmLoaderTargetA],0
 cmp [vmLoaderTargetKind],0
 je .runApply
 mov eax,[vmLoaderSelected]
 cmp eax,[vmLoaderCount]
 jae .done
 shl eax,7
 add eax,vmLoaderRows
 invoke lstrcpyA,vmLoaderTargetA,eax
.runApply:
 stdcall VmLoaderStart,2
.done:
 ret
endp

proc VmLoaderWorker,param
 mov eax,[vmLoaderAction]
 cmp eax,1
 je .fetchLoaders
 cmp eax,2
 je .apply
 cmp eax,3
 je .restore
 cmp eax,4
 je .fetchCatalog
 jmp .post
.fetchCatalog:
 stdcall VersionsFetch
 jmp .result
.restore:
 stdcall LoaderChangeRestore,vmLoaderWorkerRootW,vmLoaderWorkerIdA
 jmp .result
.fetchLoaders:
 cmp [vmLoaderWorkerKind],0
 je .post
 stdcall LoaderFetchVersions,vmLoaderWorkerBaseA,[vmLoaderWorkerKind]
 jmp .result
.apply:
 stdcall LoaderChangeApplyEx,vmLoaderWorkerRootW,vmLoaderWorkerIdA,vmLoaderWorkerBaseA,[vmLoaderWorkerKind],vmLoaderTargetA
.result:
 mov [vmLoaderResult],eax
.post:
 invoke PostMessageW,[hWnd],WM_FINISHED,0,0
 mov eax,[vmLoaderResult]
 ret
endp

proc VmLoaderFinish uses ebx
 mov ebx,[vmLoaderAction]
 mov [vmLoaderAction],0
 test ebx,ebx
 jz .done
 cmp ebx,4
 je .catalogDone
 cmp ebx,1
 jne .afterApply
 cmp [vmLoaderResult],1
 jne .clear
 stdcall VmLoaderFill
 jmp .show
.clear:
 mov [vmLoaderCount],0
 mov [vmLoaderSelected],-1
 invoke SendMessageW,[hVmLoaderList],LB_RESETCONTENT,0,0
 jmp .show
.catalogDone:
 stdcall VmLcFillMcCombo
 jmp .show
.afterApply:
 mov byte [vmLoaderTargetBaseA],0
 mov [vmLoaderTargetKind],-1
 mov [vmLoaderAutoFetched],0
 stdcall VersionPageRefresh
.show:
 cmp [vmActive],1
 jne .done
 stdcall VmLoaderOpen
 cmp [currentPage],1
 jne .done
 cmp [versionTab],0
 jne .done
 cmp [vmTab],1
 jne .done
 stdcall VmLoaderShow
.done:
 ret
endp
