#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wchar.h>
#include <shellapi.h>
#include "snow.h"
#include "schedule.h"

static HWND overlay;
static HDC buffer;
static HBITMAP bitmap,previous;
static NOTIFYICONDATAW tray;
static UINT restoreTray;
static DWORD until,previousTime;
static int armed,wasDown,resting;
static ULONGLONG nextScan,movingUntil;
static const WCHAR prefPath[]=L"Software\\Snowdesk";
static void resetSurface(void){
    int w=GetSystemMetrics(SM_CXSCREEN),h=GetSystemMetrics(SM_CYSCREEN);
    if(bitmap){SelectObject(buffer,previous);DeleteObject(bitmap);}
    BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=w;info.bmiHeader.biHeight=-h;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    bitmap=CreateDIBSection(buffer,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
    if(!bitmap){PostQuitMessage(1);return;}
    previous=SelectObject(buffer,bitmap);seedSnow(w,h);
    SetWindowPos(overlay,HWND_TOPMOST,0,0,w,h,SWP_NOACTIVATE);
}
static void setPlay(int value){
    playing=value;dragging=0;if(!value)building=-1;
    LONG_PTR style=GetWindowLongPtr(overlay,GWL_EXSTYLE);
    SetWindowLongPtr(overlay,GWL_EXSTYLE,value?(style&~WS_EX_TRANSPARENT):(style|WS_EX_TRANSPARENT));
    until=GetTickCount()+30000;
}
static int windowVisible(int id){
    HWND w=(HWND)(UINT_PTR)(unsigned)id;
    return IsWindow(w)&&IsWindowVisible(w)&&!IsIconic(w);
}
static BOOL CALLBACK frontWindow(HWND win,LPARAM param){
    RECT r;
    if(win==overlay||!IsWindowVisible(win)||IsIconic(win)||!GetWindowRect(win,&r))return TRUE;
    if(GetWindowLongPtr(win,GWL_EXSTYLE)&WS_EX_TOOLWINDOW)return TRUE;
    WCHAR cls[80];GetClassNameW(win,cls,80);
    if(!wcscmp(cls,L"Progman")||!wcscmp(cls,L"WorkerW")||!wcscmp(cls,L"Shell_TrayWnd"))return TRUE;
    if(r.right-r.left<140||r.bottom-r.top<80||r.top<16||r.top>=H||r.right<=0||r.left>=W)return TRUE;
    Ledge *next=(Ledge*)param;
    *next=(Ledge){max(0,r.left),min(W,r.right),r.top,(int)(UINT_PTR)win,3};
    return FALSE;
}
static void updateLedges(void){
    RECT r;if(SystemParametersInfo(SPI_GETWORKAREA,0,&r,0))ground.y=r.bottom;
    Ledge next={.id=-1};EnumWindows(frontWindow,(LPARAM)&next);updateRoof(next,windowVisible);
}
static void paintFrame(void){
    if(!pixels)return;
    ULONGLONG clock=GetTickCount64();
    DWORD now=(DWORD)clock;
    int down=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
    if(!down&&!wasDown&&clock>=movingUntil&&now-previousTime<26)return;
    advanceSchedule(clock/1000.);
    if(resting!=(breakEnd!=0)){
        resting=breakEnd!=0;
        LONG_PTR style=GetWindowLongPtr(overlay,GWL_EXSTYLE);
        if(resting){SetWindowLongPtr(overlay,GWL_EXSTYLE,style&~(WS_EX_TRANSPARENT|WS_EX_NOACTIVATE));SetForegroundWindow(overlay);}
        else{SetWindowLongPtr(overlay,GWL_EXSTYLE,style|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE);armed=0;}
    }
    POINT cursor;GetCursorPos(&cursor);
    breeze(cursor.x,cursor.y,fminf(.08f,(now-previousTime)/1000.f));
    int quick=(GetAsyncKeyState(VK_MENU)&0x8000)&&nearSnow(cursor.x,cursor.y);
    if(quick!=armed&&!playing&&!resting){
        LONG_PTR style=GetWindowLongPtr(overlay,GWL_EXSTYLE);
        SetWindowLongPtr(overlay,GWL_EXSTYLE,quick?(style&~WS_EX_TRANSPARENT):(style|WS_EX_TRANSPARENT));
    }
    armed=quick;
    if(dragging||armed)until=now+30000;
    if(playing&&!dragging&&(LONG)(now-until)>0)setPlay(0);
    int oldLeft=roof.left,oldRight=roof.right,oldY=roof.y;
    if(down!=wasDown||clock>=nextScan){
        updateLedges();nextScan=clock+(down?350:120);
    }else if(roof.id>0){
        RECT r;HWND w=(HWND)(UINT_PTR)(unsigned)roof.id;
        if(windowVisible(roof.id)&&GetWindowRect(w,&r)){
            roof.left=max(0,min(W,r.left));roof.right=max(0,min(W,r.right));roof.y=r.top;
        }else nextScan=0;
    }
    if(roof.left!=oldLeft||roof.right!=oldRight||roof.y!=oldY)movingUntil=clock+200;
    wasDown=down;
    render(fminf(.08f,(now-previousTime)/1000.f));previousTime=now;
    // A nonzero alpha makes empty space hit-testable only while rolling.
    if(playing||armed||resting)for(size_t i=0;i<(size_t)W*H;i++)if(!pixels[i])pixels[i]=0x01000000;
    if(resting){
        coverWithSnow(clock/1000.);
        int left=(int)ceil(breakEnd-clock/1000.);
        WCHAR label[80];swprintf(label,80,L"覆雪休息    %d:%02d",left/60,left%60);
        RECT box={W/2-135,H/2-23,W/2+135,H/2+23};
        HBRUSH background=CreateSolidBrush(RGB(230,241,249));FillRect(buffer,&box,background);DeleteObject(background);
        SetBkMode(buffer,TRANSPARENT);SetTextColor(buffer,RGB(40,65,80));
        DrawTextW(buffer,label,-1,&box,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
        GdiFlush();
        for(int y=max(0,box.top);y<min(H,box.bottom);y++)for(int x=max(0,box.left);x<min(W,box.right);x++)pixels[y*W+x]|=0xff000000u;
    }
    POINT zero={0};SIZE size={W,H};BLENDFUNCTION alpha={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    UpdateLayeredWindow(overlay,NULL,&zero,&size,buffer,&zero,0,&alpha,ULW_ALPHA);
}
static void showMenu(void){
    POINT p;GetCursorPos(&p);HMENU menu=CreatePopupMenu();
    AppendMenuW(menu,MF_GRAYED,0,L"初雪桌面  ·  Snowdesk");
    AppendMenuW(menu,MF_SEPARATOR,0,NULL);
    AppendMenuW(menu,MF_STRING,1,playing?L"取消堆雪人":L"堆雪人…（连续拖放三个雪球）");
    AppendMenuW(menu,MF_STRING,2,paused?L"继续下雪":L"暂停下雪");
    AppendMenuW(menu,lights?MF_CHECKED:0,3,L"窗沿彩灯");
    AppendMenuW(menu,0,4,L"清除积雪和雪人");
    AppendMenuW(menu,MF_SEPARATOR,0,NULL);
    const WCHAR *levels[]={L"小雪",L"中雪",L"大雪"};
    for(int i=0;i<3;i++)AppendMenuW(menu,level==i?MF_CHECKED:0,10+i,levels[i]);
    HMENU more=CreatePopupMenu(),rest=CreatePopupMenu();
    for(int i=0;i<5;i++){
        WCHAR label[64]=L"关闭";
        if(i)swprintf(label,64,L"每 %d 分钟休息 2 分钟",breakChoices[i]);
        AppendMenuW(rest,breakMinutes==breakChoices[i]?MF_CHECKED:0,20+i,label);
    }
    AppendMenuW(rest,MF_SEPARATOR,0,NULL);AppendMenuW(rest,0,19,L"立即体验一次（2 分钟）");
    AppendMenuW(more,MF_POPUP,(UINT_PTR)rest,L"覆雪休息");
    AppendMenuW(menu,MF_POPUP,(UINT_PTR)more,L"更多设置");
    AppendMenuW(menu,MF_SEPARATOR,0,NULL);AppendMenuW(menu,0,5,L"退出初雪桌面");
    HWND foreground=GetForegroundWindow();SetForegroundWindow(overlay);
    int id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,overlay,NULL);DestroyMenu(menu);
    if(foreground&&foreground!=overlay)SetForegroundWindow(foreground);
    if(id==19){startSnowBreak(GetTickCount64()/1000.);return;}
    if(id>=20&&id<25){
        DWORD minutes=breakChoices[id-20];scheduleBreak(minutes,GetTickCount64()/1000.);
        RegSetKeyValueW(HKEY_CURRENT_USER,prefPath,L"BreakInterval",REG_DWORD,&minutes,sizeof(minutes));
        return;
    }
    switch(id){case 1:setPlay(!playing);break;case 2:paused=!paused;break;case 3:lights=!lights;break;case 4:clearSnow();break;case 5:DestroyWindow(overlay);break;case 10:case 11:case 12:level=id-10;break;}
}
static LRESULT CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
    if(restoreTray&&msg==restoreTray){Shell_NotifyIconW(NIM_ADD,&tray);return 0;}
    switch(msg){
        case WM_APP+1:if(lp==WM_RBUTTONUP||lp==WM_LBUTTONUP)showMenu();return 0;
        case WM_MOUSEHWHEEL:if(resting)swipeSnow((short)HIWORD(wp)*.25f);return 0;
        case WM_TIMER:paintFrame();return 0;
        case WM_DISPLAYCHANGE:resetSurface();return 0;
        case WM_MOUSEACTIVATE:return resting?MA_ACTIVATE:MA_NOACTIVATE;
        case WM_LBUTTONDOWN:if(!resting&&(playing||armed)){SetCapture(w);beginRoll(x,y);}return 0;
        case WM_MOUSEMOVE:if(dragging)roll(x,y);return 0;
        case WM_LBUTTONUP:if(dragging){finishRoll(x,y);ReleaseCapture();if(!playing)setPlay(0);}return 0;
        case WM_CAPTURECHANGED:if(dragging)setPlay(0);return 0;
        case WM_DESTROY:KillTimer(w,1);Shell_NotifyIconW(NIM_DELETE,&tray);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE prev,LPSTR cmd,int show){
    HANDLE single=CreateMutexW(NULL,FALSE,L"Local\\Snowdesk.15CC03");
    if(GetLastError()==ERROR_ALREADY_EXISTS)return 0;
    DWORD minutes=0,bytes=sizeof(minutes);
    RegGetValueW(HKEY_CURRENT_USER,prefPath,L"BreakInterval",RRF_RT_REG_DWORD,NULL,&minutes,&bytes);
    scheduleBreak(minutes,GetTickCount64()/1000.);
    SetProcessDPIAware();
    WNDCLASSW cls={0};cls.hInstance=instance;cls.lpfnWndProc=procedure;cls.lpszClassName=L"SnowdeskOverlay";cls.hCursor=LoadCursor(NULL,IDC_ARROW);
    RegisterClassW(&cls);overlay=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,cls.lpszClassName,L"初雪桌面",WS_POPUP,0,0,1,1,NULL,NULL,instance,NULL);
    if(!overlay)return 1;
    buffer=CreateCompatibleDC(NULL);resetSurface();restoreTray=RegisterWindowMessageW(L"TaskbarCreated");
    tray.cbSize=sizeof(tray);tray.hWnd=overlay;tray.uID=1;tray.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;tray.uCallbackMessage=WM_APP+1;tray.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
    if(!tray.hIcon)tray.hIcon=LoadIcon(NULL,IDI_APPLICATION);
    wcscpy(tray.szTip,L"初雪桌面 Snowdesk · 点击玩雪");
    Shell_NotifyIconW(NIM_ADD,&tray);ShowWindow(overlay,SW_SHOWNOACTIVATE);SetTimer(overlay,1,16,NULL);MSG msg;
    while(GetMessageW(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    SelectObject(buffer,previous);DeleteObject(bitmap);DeleteDC(buffer);CloseHandle(single);return 0;
}
