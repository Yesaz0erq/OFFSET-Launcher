; UI workspace for "Import Complete Package" (from existing Prism Launcher or PCL/.minecraft root).
section '.liuid' data readable writeable
hLiRoot          dd 0
hLiList          dd 0
hLiFolder        dd 0
liUiControls     dd 3 dup(0)
liUiSelIdx       dd -1
liTagPrismW      du '[Prism] ',0
liTagPclW        du '[PCL] ',0
liSepDotW        du '  ',00B7h,'  ',0
liSepSlashW      du ' / ',0
liSpaceW         du ' ',0
liBadgePrismFmt  du 'Prism / MultiMC  ',00B7h,'  %u',0
liBadgePclFmt    du 'PCL / .minecraft  ',00B7h,'  %u',0
liFallbackHashA  db 'fullpack00000000000000000000000000000000',0
liUiRootW        rw 1024
liUiFolderW      rw 128
liUiBadgeW       rw 128
liUiLineW        rw 512
liUiPartW        rw 256

section '.liuic' code readable executable
 nop

proc CreateLiControls
 stdcall NewControl,editClass,ES_AUTOHSCROLL,421,290,262,516,22
 mov [hLiRoot],eax
 mov [liUiControls],eax
 invoke SendMessageW,eax,EM_SETLIMITTEXT,900,0
 invoke SendMessageW,eax,1501h,0,sLiRootCue
 stdcall NewControl,listClass,LBS_NOTIFY+LBS_NOINTEGRALHEIGHT+WS_VSCROLL,422,286,334,772,164
 mov [hLiList],eax
 mov [liUiControls+4],eax
 stdcall NewControl,editClass,ES_AUTOHSCROLL,423,450,521,604,22
 mov [hLiFolder],eax
 mov [liUiControls+8],eax
 invoke SendMessageW,eax,EM_SETLIMITTEXT,80,0
 ret
endp

proc HideLiControls uses esi
 xor esi,esi
.loop:
 invoke ShowWindow,dword [liUiControls+esi*4],SW_HIDE
 inc esi
 cmp esi,3
 jb .loop
 ret
endp

proc EnableLiControls uses esi,enabled
 xor esi,esi
.loop:
 invoke EnableWindow,dword [liUiControls+esi*4],[enabled]
 inc esi
 cmp esi,3
 jb .loop
 ret
endp

proc ShowLiControls uses esi
 xor esi,esi
.loop:
 invoke ShowWindow,dword [liUiControls+esi*4],SW_SHOW
 inc esi
 cmp esi,3
 jb .loop
 ret
endp

proc LiUiSuggestFolder uses ebx esi
 mov eax,[liSelected]
 cmp eax,[liCount]
 jae .clear
 imul eax,LI_STRIDE
 lea esi,[liItems+eax+LI_NAME_A]
 invoke MultiByteToWideChar,65001,0,esi,-1,packImportNameW,256
 test eax,eax
 jz .clear
 invoke lstrcpyA,packImportHashA,liFallbackHashA
 stdcall PackSuggestImportFolder
 invoke lstrcpyW,liUiFolderW,packImportFolderW
 invoke SetWindowTextW,[hLiFolder],liUiFolderW
 ret
.clear:
 mov word [liUiFolderW],0
 invoke SetWindowTextW,[hLiFolder],emptyW
 ret
endp

proc LiUiFillList uses ebx esi edi
 invoke SendMessageW,[hLiList],LB_RESETCONTENT,0,0
 mov word [liUiBadgeW],0
 cmp [liCount],0
 je .done
 mov eax,liBadgePclFmt
 cmp [liDetectedKind],LI_TYPE_PRISM
 jne @f
 mov eax,liBadgePrismFmt
@@:
 cinvoke wsprintfW,liUiBadgeW,eax,[liCount]
 xor esi,esi
.loop:
 cmp esi,[liCount]
 jae .select
 mov eax,esi
 imul eax,LI_STRIDE
 lea ebx,[liItems+eax]
 mov eax,liTagPclW
 cmp dword [ebx+LI_TYPE],LI_TYPE_PRISM
 jne @f
 mov eax,liTagPrismW
@@:
 invoke lstrcpyW,liUiLineW,eax
 lea eax,[ebx+LI_NAME_A]
 invoke MultiByteToWideChar,65001,0,eax,-1,liUiPartW,256
 invoke lstrcatW,liUiLineW,liUiPartW
 lea eax,[ebx+LI_BASE_A]
 cmp byte [eax],0
 je .add
 invoke lstrcatW,liUiLineW,liSepDotW
 lea eax,[ebx+LI_BASE_A]
 invoke MultiByteToWideChar,65001,0,eax,-1,liUiPartW,128
 invoke lstrcatW,liUiLineW,liUiPartW
 mov edi,dword [ebx+LI_LOADER_KIND]
 cmp edi,4
 ja .add
 invoke lstrcatW,liUiLineW,liSepSlashW
 invoke lstrcatW,liUiLineW,dword [vUiNames+edi*4]
 test edi,edi
 jz .add
 lea eax,[ebx+LI_LOADER_A]
 cmp byte [eax],0
 je .add
 invoke lstrcatW,liUiLineW,liSpaceW
 lea eax,[ebx+LI_LOADER_A]
 invoke MultiByteToWideChar,65001,0,eax,-1,liUiPartW,128
 invoke lstrcatW,liUiLineW,liUiPartW
.add:
 invoke SendMessageW,[hLiList],LB_ADDSTRING,0,liUiLineW
 inc esi
 jmp .loop
.select:
 mov [liSelected],0
 invoke SendMessageW,[hLiList],LB_SETCURSEL,0,0
 stdcall LiUiSuggestFolder
.done:
 ret
endp

proc LiUiBrowse
 cmp [busy],0
 jne .done
 invoke GetWindowTextW,[hLiRoot],liUiRootW,1024
 stdcall PickFolder,liUiRootW,sLiPickTitle
 test eax,eax
 jz .done
 invoke lstrcpyW,liUiRootW,pickPathW
 invoke SetWindowTextW,[hLiRoot],liUiRootW
 stdcall LiUiStartScan
.done:
 ret
endp

proc LiUiStartScan
 cmp [busy],0
 jne .done
 invoke GetWindowTextW,[hLiRoot],liUiRootW,1024
 cmp word [liUiRootW],0
 je .bad
 mov [packUiResult],0
 mov [packUiAction],8
 stdcall StartWorker,PackWorker
 ret
.bad:
 stdcall SetStatusA,liMsgBadRoot
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp

proc LiUiStartImport
 cmp [busy],0
 jne .done
 cmp [liCount],0
 je .needSel
 invoke SendMessageW,[hLiList],LB_GETCURSEL,0,0
 cmp eax,[liCount]
 jae .needSel
 mov [liUiSelIdx],eax
 mov [liSelected],eax
 invoke GetWindowTextW,[hLiFolder],liUiFolderW,128
 stdcall PackImportLeafSafe,liUiFolderW
 test eax,eax
 jz .badFolder
 invoke lstrcpyW,packImportFolderW,liUiFolderW
 stdcall PackImportFolderState
 cmp eax,1
 jne .badFolder
 mov [packUiResult],0
 mov [packUiAction],9
 stdcall StartWorker,PackWorker
 ret
.needSel:
 stdcall SetStatusA,liMsgNeedSelect
 invoke InvalidateRect,[hWnd],0,0
 ret
.badFolder:
 invoke lstrcpyW,statusText,sPackImportInvalidFolder
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp

proc LiUiClear
 cmp [busy],0
 jne .done
 mov [liCount],0
 mov [liDetectedKind],0
 mov [liSelected],-1
 mov word [liUiBadgeW],0
 mov word [liUiFolderW],0
 invoke SendMessageW,[hLiList],LB_RESETCONTENT,0,0
 invoke SetWindowTextW,[hLiFolder],emptyW
 invoke lstrcpyW,statusText,sReady
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp

proc LiUiFinish
 cmp [packUiAction],8
 jne .imported
 stdcall LiUiFillList
 invoke InvalidateRect,[hWnd],0,0
 ret
.imported:
 cmp [packUiAction],9
 jne .done
 cmp [packUiResult],1
 jne .done
 ; Auto-activate the newly imported complete pack so Play / Versions / Mods
 ; immediately point at the imported instance and display all its mods!
 cmp word [pkDestination],0
 je .showLocal
 cmp byte [packInstalledVersion],0
 je .showLocal
 invoke lstrcpyW,gameDir,pkDestination
 invoke SetWindowTextW,[hGameDir],gameDir
 invoke lstrcpyA,selectedVersion,packInstalledVersion
 mov [muCheckedCount],0
 stdcall EngineScanVersions,[hVersion]
 stdcall ShowHomeVersion
 stdcall SaveSettings
 stdcall RefreshHomeVersionSettings
.showLocal:
 mov [packTab],1
 stdcall PackScanLocal
 stdcall SyncPage
.done:
 ret
endp

proc LiUiCommand,wparam
 cmp [currentPage],5
 jne .done
 cmp [packTab],3
 jne .done
 cmp [busy],0
 jne .done
 mov eax,[wparam]
 mov edx,eax
 shr edx,16
 and eax,0FFFFh
 cmp eax,422
 jne .done
 cmp edx,LBN_SELCHANGE
 jne .done
 invoke SendMessageW,[hLiList],LB_GETCURSEL,0,0
 cmp eax,[liCount]
 jae .done
 mov [liSelected],eax
 stdcall LiUiSuggestFolder
 invoke InvalidateRect,[hWnd],0,0
.done:
 ret
endp

proc PaintLiImport,dc
 stdcall Card,252,185,836,428,18
 stdcall Text,[dc],sLiSubtitle,280,200,784,22,[fSmall],T_SECOND
 stdcall Text,[dc],sLiRootLabel,280,230,536,20,[fSmall],T_SECOND
 stdcall Field,280,254,536,38,[hLiRoot]
 stdcall Button,[dc],sBrowse,828,254,114,38,0
 stdcall Button,[dc],sLiScan,950,254,114,38,1
 stdcall Text,[dc],sLiVersionsLabel,280,304,460,20,[fSmall],T_SECOND
 cmp word [liUiBadgeW],0
 je @f
 stdcall TextDraw,liUiBadgeW,750,304,314,20,[fSmall],T_MUTED,DT_RIGHT,0
@@:
 stdcall FillRR,280,328,784,176,10,A_FIELD
 stdcall StrokeRR,280,328,784,176,10,A_FIELDLINE,10
 stdcall Text,[dc],sPackImportFolder,280,520,154,24,[fSmall],T_SECOND
 stdcall Field,440,514,624,36,[hLiFolder]
 stdcall Text,[dc],sLiHint,440,556,624,20,[fSmall],T_MUTED
 stdcall TextDraw,packRoot,440,578,624,18,[fMonoSmall],T_MUTED,DT_LEFT+DT_PATH_ELLIPSIS,0
 stdcall Button,[dc],sLiImportBtn,252,620,220,42,1
 stdcall Button,[dc],sLiClearBtn,492,620,172,42,0
 ret
endp

proc ClickLiImport,x,y
 cmp [busy],0
 jne .done
 ; Browse / Scan buttons (y=254..292)
 cmp [y],254
 jb .footer
 cmp [y],292
 ja .footer
 cmp [x],828
 jb .done
 cmp [x],942
 jbe .browse
 cmp [x],950
 jb .done
 cmp [x],1064
 ja .done
 stdcall LiUiStartScan
 ret
.browse:
 stdcall LiUiBrowse
 ret
.footer:
 cmp [y],620
 jb .done
 cmp [y],662
 ja .done
 cmp [x],252
 jb .done
 cmp [x],472
 jbe .import
 cmp [x],492
 jb .done
 cmp [x],664
 ja .done
 stdcall LiUiClear
 ret
.import:
 stdcall LiUiStartImport
.done:
 ret
endp
