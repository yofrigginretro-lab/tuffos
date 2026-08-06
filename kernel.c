typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int i32;

static u16* const VGA = (u16*)0xB8000;
static const int W = 80, H = 25;
static int row = 0, col = 0;
static u8 attr = 0x0E;

static inline u8 inb(u16 p){ u8 r; __asm__ volatile("inb %1,%0":"=a"(r):"Nd"(p)); return r; }
static inline void outb(u16 p, u8 v){ __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p)); }
static inline u16 inw(u16 p){ u16 r; __asm__ volatile("inw %1,%0":"=a"(r):"Nd"(p)); return r; }

static void scroll(void){
  for(int r=1;r<H;r++)
    for(int c=0;c<W;c++)
      VGA[(r-1)*W+c] = VGA[r*W+c];
  for(int c=0;c<W;c++) VGA[(H-1)*W+c] = (u16)' ' | (attr<<8);
  row = H-1;
}
static void putc(char ch){
  if(ch=='\n'){ col=0; row++; }
  else if(ch=='\b'){ if(col>0){ col--; VGA[row*W+col]=(u16)' '|(attr<<8); } }
  else { VGA[row*W+col] = (u16)ch | (attr<<8); col++; if(col>=W){ col=0; row++; } }
  if(row>=H) scroll();
}
static void print(const char* s){ while(*s) putc(*s++); }
static void println(const char* s){ print(s); putc('\n'); }
static void clear(void){
  for(int i=0;i<W*H;i++) VGA[i] = (u16)' ' | (attr<<8);
  row=0; col=0;
}
static void setcolor(u8 c){ attr = c; }

static int streq(const char* a, const char* b){
  while(*a && *b){ if(*a!=*b) return 0; a++; b++; }
  return *a==*b;
}
static int starts(const char* s, const char* pre){
  while(*pre){ if(*s!=*pre) return 0; s++; pre++; }
  return 1;
}
static void itoa(i32 v, char* buf){
  int neg = v<0; u32 u = neg? (u32)(-v) : (u32)v;
  char tmp[12]; int n=0;
  if(u==0) tmp[n++]='0';
  while(u){ tmp[n++] = '0'+(u%10); u/=10; }
  int i=0;
  if(neg) buf[i++]='-';
  while(n>0) buf[i++]=tmp[--n];
  buf[i]=0;
}
static int atoi_(const char* s){
  int neg=0; if(*s=='-'){ neg=1; s++; }
  int v=0; while(*s>='0'&&*s<='9'){ v=v*10+(*s-'0'); s++; }
  return neg? -v : v;
}
static void printint(i32 v){ char b[12]; itoa(v,b); print(b); }
static void printhex(u32 v){
  char* h = "0123456789ABCDEF";
  char buf[9]; buf[8]=0;
  for(int i=7;i>=0;i--){ buf[i]=h[v&0xF]; v>>=4; }
  print("0x"); print(buf);
}

static u32 rng_state = 2166136261u;
static void rng_feed(u32 x){ rng_state ^= x; rng_state *= 16777619u; }
static u32 rng(void){ rng_state = rng_state*1103515245u+12345u; return (rng_state>>16)&0x7fff; }

static const char scan_lower[128] = {
0,27,'1','2','3','4','5','6','7','8','9','0','-','=','\b','\t',
'q','w','e','r','t','y','u','i','o','p','[',']','\n',0,
'a','s','d','f','g','h','j','k','l',';','\'','`',0,'\\',
'z','x','c','v','b','n','m',',','.','/',0,'*',0,' ',0
};
static char read_key(void){
  for(;;){
    if(inb(0x64)&1){
      u8 sc = inb(0x60);
      rng_feed(sc);
      if(sc & 0x80) continue;
      if(sc < 128) return scan_lower[(int)sc];
    }
  }
}
static void read_line(char* buf, int max){
  int n=0;
  for(;;){
    char c = read_key();
    if(c=='\n'){ putc('\n'); buf[n]=0; return; }
    else if(c=='\b'){ if(n>0){ n--; putc('\b'); } }
    else if(c && n<max-1){ buf[n++]=c; putc(c); }
  }
}

/* ---------------- IDT / exception handlers ---------------- */
typedef struct { u16 base_lo; u16 sel; u8 zero; u8 flags; u16 base_hi; } __attribute__((packed)) idt_entry_t;
typedef struct { u16 limit; u32 base; } __attribute__((packed)) idt_ptr_t;
static idt_entry_t idt[256];
static idt_ptr_t idtp;
extern void idt_flush(u32);

typedef struct {
  u32 ds;
  u32 edi, esi, ebp, esp_orig, ebx, edx, ecx, eax;
  u32 int_no, err_code;
  u32 eip, cs, eflags;
} registers_t;

extern void isr0(void); extern void isr1(void); extern void isr2(void); extern void isr3(void);
extern void isr4(void); extern void isr5(void); extern void isr6(void); extern void isr7(void);
extern void isr8(void); extern void isr9(void); extern void isr10(void); extern void isr11(void);
extern void isr12(void); extern void isr13(void); extern void isr14(void); extern void isr15(void);
extern void isr16(void); extern void isr17(void); extern void isr18(void);

static void idt_set(int n, u32 base, u16 sel, u8 flags){
  idt[n].base_lo = base & 0xFFFF;
  idt[n].base_hi = (base>>16)&0xFFFF;
  idt[n].sel = sel;
  idt[n].zero = 0;
  idt[n].flags = flags;
}

static void panic_halt(const char* title, const char* line2){
  setcolor(0x4F);
  clear();
  println(title);
  println(line2);
  println("The Supreme Ladder Has Been Notified. Not Ture.");
  println("System Halted. Reboot To Continue. Okay.");
  __asm__ volatile("cli");
  for(;;) __asm__ volatile("hlt");
}

void isr_handler(registers_t regs){
  static char buf[40];
  if(regs.int_no==0){
    panic_halt("TUFF PANIC. DIVIDE BY ZERO.", "Skif! You Divided By 0. Untuff.");
  } else if(regs.int_no==13){
    print("Err Code: "); printhex(regs.err_code); putc('\n');
    (void)buf;
    panic_halt("TUFF PANIC. GENERAL PROTECTION FAULT.", "Skif! A Segment Went Very Didy.");
  } else if(regs.int_no==14){
    u32 cr2; __asm__ volatile("mov %%cr2,%0":"=r"(cr2));
    print("Faulting Address: "); printhex(cr2); putc('\n');
    panic_halt("TUFF PANIC. PAGE FAULT.", "Skif! Toes Went Looking Somewhere Untuff.");
  } else {
    panic_halt("TUFF PANIC. UNKNOWN FAULT.", "Skif! Something Reached Demice.");
  }
}

static void idt_install(void){
  idtp.limit = sizeof(idt)-1;
  idtp.base = (u32)&idt;
  for(int i=0;i<256;i++) idt_set(i,0,0,0);
  idt_set(0,(u32)isr0,0x08,0x8E);
  idt_set(1,(u32)isr1,0x08,0x8E);
  idt_set(2,(u32)isr2,0x08,0x8E);
  idt_set(3,(u32)isr3,0x08,0x8E);
  idt_set(4,(u32)isr4,0x08,0x8E);
  idt_set(5,(u32)isr5,0x08,0x8E);
  idt_set(6,(u32)isr6,0x08,0x8E);
  idt_set(7,(u32)isr7,0x08,0x8E);
  idt_set(8,(u32)isr8,0x08,0x8E);
  idt_set(9,(u32)isr9,0x08,0x8E);
  idt_set(10,(u32)isr10,0x08,0x8E);
  idt_set(11,(u32)isr11,0x08,0x8E);
  idt_set(12,(u32)isr12,0x08,0x8E);
  idt_set(13,(u32)isr13,0x08,0x8E);
  idt_set(14,(u32)isr14,0x08,0x8E);
  idt_set(15,(u32)isr15,0x08,0x8E);
  idt_set(16,(u32)isr16,0x08,0x8E);
  idt_set(17,(u32)isr17,0x08,0x8E);
  idt_set(18,(u32)isr18,0x08,0x8E);
  idt_flush((u32)&idtp);
}

/* ---------------- paging (identity map 16MB) ---------------- */
static u32 page_directory[1024] __attribute__((aligned(4096)));
static u32 page_tables[4][1024] __attribute__((aligned(4096)));

static void paging_install(void){
  for(int t=0;t<4;t++){
    for(int i=0;i<1024;i++) page_tables[t][i] = ((t*1024+i)*0x1000) | 3;
    page_directory[t] = ((u32)page_tables[t]) | 3;
  }
  for(int d=4;d<1024;d++) page_directory[d] = 0x00000002;
  __asm__ volatile(
    "mov %0,%%eax\n"
    "mov %%eax,%%cr3\n"
    "mov %%cr0,%%eax\n"
    "or $0x80000000,%%eax\n"
    "mov %%eax,%%cr0\n"
    : : "r"(page_directory) : "eax"
  );
}

/* ---------------- ATA PIO driver ---------------- */
static void ata_read_sectors(u32 lba, u8 count, void* buf){
  while(inb(0x1F7)&0x80);
  outb(0x1F6, (u8)(0xE0 | ((lba>>24)&0x0F)));
  outb(0x1F2, count);
  outb(0x1F3, (u8)lba);
  outb(0x1F4, (u8)(lba>>8));
  outb(0x1F5, (u8)(lba>>16));
  outb(0x1F7, 0x20);
  u16* p = (u16*)buf;
  for(int s=0;s<count;s++){
    while(inb(0x1F7)&0x80);
    while(!(inb(0x1F7)&0x08));
    for(int i=0;i<256;i++) p[i] = inw(0x1F0);
    p += 256;
  }
}

/* ---------------- addon ABI ---------------- */
typedef struct {
  void (*print)(const char*);
  void (*println)(const char*);
  void (*read_line)(char*, int);
  u32 (*rng)(void);
  void (*clear)(void);
} tuff_api;
static tuff_api api = { print, println, read_line, rng, clear };

#define ADDON_LBA 2048
#define ADDON_SECTORS 128
#define ADDON_ADDR 0x200000

static void cmd_addon(void){
  void* target = (void*)ADDON_ADDR;
  ata_read_sectors(ADDON_LBA, ADDON_SECTORS, target);
  void (*entry)(tuff_api*) = (void(*)(tuff_api*))target;
  entry(&api);
}

/* ---------------- calculator ---------------- */
static i32 calc_eval(const char** p);
static i32 calc_factor(const char** p){
  while(**p==' ') (*p)++;
  if(**p=='('){ (*p)++; i32 v = calc_eval(p); while(**p==' ')(*p)++; if(**p==')') (*p)++; return v; }
  int neg=0;
  if(**p=='-'){ neg=1; (*p)++; }
  i32 v=0;
  while(**p>='0'&&**p<='9'){ v=v*10+(**p-'0'); (*p)++; }
  return neg? -v : v;
}
static i32 calc_term(const char** p){
  i32 v = calc_factor(p);
  for(;;){
    while(**p==' ') (*p)++;
    if(**p=='*'){ (*p)++; v *= calc_factor(p); }
    else if(**p=='/'){ (*p)++; i32 d = calc_factor(p); v = d? v/d : 0; }
    else break;
  }
  return v;
}
static i32 calc_eval(const char** p){
  i32 v = calc_term(p);
  for(;;){
    while(**p==' ') (*p)++;
    if(**p=='+'){ (*p)++; v += calc_term(p); }
    else if(**p=='-'){ (*p)++; v -= calc_term(p); }
    else break;
  }
  return v;
}
static void cmd_calc(const char* expr){
  const char* p = expr;
  i32 v = calc_eval(&p);
  print("= "); printint(v); putc('\n');
}

/* ---------------- files ---------------- */
typedef struct { const char* name; const char* body; } tuffile;
static tuffile files[] = {
  {"poem.txt", "Jery Is Tuff.\nJery Is Not Didy.\nThe End. Okay."},
  {"toes.txt", "My Toes Know Where The Snacks Are.\nHis Toes Dont Know Whats Happening."},
  {"kernel.tuff", "TuffKernel 7.0.0-ture. Status: Not Skif."},
  {"ladder.cfg", "Current Supreme Ladder: Unknown. Toes Dont Know Yet."},
};
static const int nfiles = 4;
static void cmd_ls(void){ for(int i=0;i<nfiles;i++){ print("  "); println(files[i].name); } }
static void cmd_cat(const char* name){
  for(int i=0;i<nfiles;i++) if(streq(files[i].name, name)){ println(files[i].body); return; }
  println("Skif! No Such File. Untuff.");
}

static void cmd_browser(const char* arg){
  if(streq(arg,"home")||streq(arg,"")){
    println("Tuffgle. Toes Knowing Whats Out There.");
    println("Type: browser wiki   or   browser ladder");
  } else if(streq(arg,"wiki")){
    println("TuffWiki: Tufflandia.");
    println("Tuff Has Roughly 67 Meanings Plus 2 Trillion Theories.");
    println("The Supreme Ladder Leads The Nation. Named By A Typo.");
  } else if(streq(arg,"ladder")){
    println("Official Site Of The Supreme Ladder.");
    println("Very Busy Doing Supreme Ladder Things. Okay.");
  } else println("Skif! Unknown Page.");
}

/* ---------------- games ---------------- */
static void ttt_print(char* b){
  for(int i=0;i<9;i++){ putc(b[i]); if(i%3!=2) print("|"); else putc('\n'); }
}
static int ttt_winner(char* b){
  static const int L[8][3] = {{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
  for(int i=0;i<8;i++){
    int a=L[i][0],c=L[i][1],d=L[i][2];
    if(b[a]!=' ' && b[a]==b[c] && b[a]==b[d]) return b[a];
  }
  int full=1; for(int i=0;i<9;i++) if(b[i]==' ') full=0;
  return full? -1 : 0;
}
static void cmd_ttt(void){
  char b[9]; for(int i=0;i<9;i++) b[i]=' ';
  char line[16];
  println("Tuff-Tac-Toe. You Are X. Pick A Spot 1-9.");
  for(;;){
    ttt_print(b);
    print("spot> ");
    read_line(line,16);
    int pos = atoi_(line)-1;
    if(pos<0||pos>8||b[pos]!=' '){ println("Skif! Bad Spot."); continue; }
    b[pos]='X';
    int w = ttt_winner(b);
    if(w=='X'){ ttt_print(b); println("Ture! You Win. Tuff."); return; }
    if(w==-1){ ttt_print(b); println("Its A Tie. Untuff."); return; }
    int empt[9], ne=0;
    for(int i=0;i<9;i++) if(b[i]==' ') empt[ne++]=i;
    b[empt[rng()%ne]] = 'O';
    w = ttt_winner(b);
    if(w=='O'){ ttt_print(b); println("Skif! Computer Wins. Untuff."); return; }
    if(w==-1){ ttt_print(b); println("Its A Tie. Untuff."); return; }
  }
}
static void cmd_guess(void){
  int target = (rng()%100)+1;
  char line[16];
  println("Tuff Guess. Pick A Number 1-100. Type 0 To Quit.");
  for(;;){
    print("guess> ");
    read_line(line,16);
    int g = atoi_(line);
    if(g==0){ println("Okay. Quitting."); return; }
    if(g==target){ println("Ture! You Got It. Tuff."); return; }
    if(g<target) println("Higher. Ahh.");
    else println("Lower. Ahh.");
  }
}

static void cmd_crash(const char* arg){
  if(streq(arg,"de")){
    volatile int x=1, y=0;
    volatile int z = x/y;
    (void)z;
  } else if(streq(arg,"gp")){
    __asm__ volatile("mov $0xFFFF,%ax\n mov %ax,%ds");
  } else if(streq(arg,"pf")){
    volatile u32* bad = (volatile u32*)0x4000000;
    volatile u32 v = *bad;
    (void)v;
  } else println("Usage: crash de|gp|pf.");
}

static void cmd_about(void){
  println("TUFFOS.");
  println("Kernel: TuffKernel 7.0.0-ture.");
  println("Boot: Custom Two-Stage Loader. No Grub.");
  println("Shell: Toebash 3.2.");
  println("Supreme Ladder: Unknown. Toes Dont Know Yet.");
  println("Toes Knowing: 100%.");
}
static void cmd_help(void){
  println("Commands. Okay.");
  println("  help  about  clear  ls  cat <f>  calc <expr>");
  println("  browser <home|wiki|ladder>  ttt  guess  addon");
  println("  crash <de|gp|pf>  reboot");
}
static void reboot(void){
  u8 t;
  do { t = inb(0x64); } while(t & 0x02);
  outb(0x64, 0xFE);
  for(;;);
}

void kernel_main(void){
  idt_install();
  paging_install();
  clear();
  setcolor(0x0E);
  println("TUFFOS. TuffKernel 7.0.0-ture.");
  setcolor(0x0F);
  println("Hey. Type help For Commands. Okay.");
  char line[128];
  for(;;){
    setcolor(0x0A); print("toes> "); setcolor(0x0F);
    read_line(line, 128);
    if(streq(line,"")) continue;
    else if(streq(line,"help")) cmd_help();
    else if(streq(line,"about")) cmd_about();
    else if(streq(line,"clear")) clear();
    else if(streq(line,"ls")) cmd_ls();
    else if(starts(line,"cat ")) cmd_cat(line+4);
    else if(starts(line,"calc ")) cmd_calc(line+5);
    else if(starts(line,"browser ")) cmd_browser(line+8);
    else if(streq(line,"browser")) cmd_browser("");
    else if(streq(line,"ttt")) cmd_ttt();
    else if(streq(line,"guess")) cmd_guess();
    else if(streq(line,"addon")) cmd_addon();
    else if(starts(line,"crash ")) cmd_crash(line+6);
    else if(streq(line,"reboot")) reboot();
    else println("Skif! Unknown Command. Type help.");
  }
}
