#include <Protocol/SimpleTextInEx.h>
typedef EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL X;
static EFI_STATUS rstx(X*x,BOOLEAN b){return resetin(NULL,b);}
static EFI_STATUS readx(X*x,EFI_KEY_DATA*d){d->KeyState.KeyShiftState=0;d->KeyState.KeyToggleState=0;return readkey(NULL,&d->Key);}
static EFI_STATUS state(X*x,EFI_KEY_TOGGLE_STATE*t){return EFI_UNSUPPORTED;}
static struct {EFI_KEY_DATA data;EFI_KEY_NOTIFY_FUNCTION fn;} hooks[32];
static EFI_STATUS regx(X*x,EFI_KEY_DATA*d,EFI_KEY_NOTIFY_FUNCTION fn,VOID**h){
 for(int i=0;i<32;i++)if(!hooks[i].fn){hooks[i].fn=fn;hooks[i].data=*d;*h=&hooks[i];return OK;}return EFI_OUT_OF_RESOURCES;
}
static EFI_STATUS unreg(X*x,VOID*h){for(int i=0;i<32;i++)if(h==&hooks[i]){hooks[i].fn=NULL;return OK;}return EFI_INVALID_PARAMETER;}
static X inputx={rstx,readx,NULL,state,regx,unreg};
static EFI_GUID xg=EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL_GUID;
