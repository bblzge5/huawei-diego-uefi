typedef struct {EFI_GUID g;CHAR16 name[96];UINT32 attr;UINTN size;UINT8 data[2048];} Var;
static Var vars[96];
static void copy(void*dst,const void*src,UINTN n){UINT8*d=dst;const UINT8*s=src;while(n--)*d++=*s++;}
static UINTN chars(CHAR16*s){UINTN i=0;while(s[i])i++;return i+1;}
static int find(CHAR16*n,EFI_GUID*g){
 for(int i=0;i<96;i++)if(vars[i].size){
  int j=0;while(j<16&&((UINT8*)g)[j]==((UINT8*)&vars[i].g)[j])j++;
  if(j!=16)continue;
  j=0;while(n[j]&&n[j]==vars[i].name[j])j++;
  if(!n[j]&&!vars[i].name[j])return i;
 }return -1;
}
static EFI_STATUS getvar(CHAR16*n,EFI_GUID*g,UINT32*a,UINTN*l,VOID*v){
 int i=find(n,g);if(i<0)return EFI_NOT_FOUND;
 Var*q=&vars[i];if(a)*a=q->attr;UINTN z=*l;*l=q->size;
 if(z<q->size)return EFI_BUFFER_TOO_SMALL;copy(v,q->data,q->size);return OK;
}
static EFI_STATUS setvar(CHAR16*n,EFI_GUID*g,UINT32 a,UINTN l,VOID*v){
 if(!n||!g||!*n||chars(n)>96||l>2048)return EFI_INVALID_PARAMETER;
 if(a&EFI_VARIABLE_NON_VOLATILE)return EFI_WRITE_PROTECTED;
 int i=find(n,g);if(!l){if(i<0)return EFI_NOT_FOUND;vars[i].size=0;return OK;}
 if(i<0){i=0;while(i<96&&vars[i].size)i++;if(i==96)return EFI_OUT_OF_RESOURCES;}
 Var*q=&vars[i];q->g=*g;copy(q->name,n,chars(n)*2);q->attr=a;q->size=l;copy(q->data,v,l);return OK;
}
static EFI_STATUS nextvar(UINTN*l,CHAR16*n,EFI_GUID*g){
 int i=*n?find(n,g):-1;
 if(*n&&i<0)return EFI_NOT_FOUND;
 while(++i<96)if(vars[i].size){
  UINTN z=*l;*l=chars(vars[i].name)*2;if(z<*l)return EFI_BUFFER_TOO_SMALL;
  *g=vars[i].g;copy(n,vars[i].name,*l);return OK;
 }return EFI_NOT_FOUND;
}
