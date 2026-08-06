#include "addon_abi.h"

static int streq(const char* a, const char* b){
  while(*a && *b){ if(*a!=*b) return 0; a++; b++; }
  return *a==*b;
}

__attribute__((section(".start")))
void _start(tuff_api* api){
  api->println("Tuff Duel. Rock, Paper, Or Skif (Scissors).");
  char line[16];
  const char* opts[3] = {"rock","paper","skif"};
  for(;;){
    api->print("pick (rock/paper/skif/quit)> ");
    api->read_line(line,16);
    if(streq(line,"quit")){ api->println("Okay. Bye."); return; }
    int p=-1;
    if(streq(line,"rock")) p=0;
    else if(streq(line,"paper")) p=1;
    else if(streq(line,"skif")) p=2;
    else { api->println("Skif! Bad Pick."); continue; }
    int c = (int)(api->rng()%3);
    api->print("Computer Picked: "); api->println(opts[c]);
    if(c==p) api->println("Tie. Neither Tuff Nor Untuff.");
    else if((p==0&&c==2)||(p==1&&c==0)||(p==2&&c==1)) api->println("Ture! You Win. Tuff.");
    else api->println("Skif! You Lose. Untuff.");
  }
}
