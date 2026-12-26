#include "language.h"
#include "tutor.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "llama.h"
#include "vocab.h"
#include "guide.h"
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static _Alignas(4) unsigned char cache[LLAMA_KV_BYTES];
void init_tutor(void) { llama_init(cache); }
int lessons(void) { return COUNT(titles); }
const char *title(int j) { return j>=0 && j<lessons() ? titles[j] : ""; }

static char lower_ro(const unsigned char **p) {
    unsigned c=*(*p)++;
    if (c>=128 && **p>=128 && **p<192) {
        c=c*256+*(*p)++;
        switch(c) {
        case 0xc482: case 0xc483: case 0xc382: case 0xc3a2: return 'a';
        case 0xc38e: case 0xc3ae: return 'i';
        case 0xc898: case 0xc899: case 0xc59e: case 0xc59f: return 's';
        case 0xc89a: case 0xc89b: case 0xc5a2: case 0xc5a3: return 't';
        }
    }
    if (c>='A' && c<='Z') return c+32;
    if ((c>='a'&&c<='z')||(c>='0'&&c<='9')) return c;
    return ' ';
}

static void clean(const char *in,char *out) {
    const unsigned char *p=(const unsigned char *)in;
    int n=0;
    while (*p && n<INPUT_MAX) {
        char c=lower_ro(&p);
        if(c!=' ' || (n && out[n-1]!=' ')) out[n++]=c;
    }
    if(n && out[n-1]==' ') n--;
    out[n]=0;
}
static const char *word(int id) { return vocab_data+vocab_offset[id]; }
static int lookup(const char *w) {
    int l=0,h=VOCAB_SIZE-1;
    while(l<=h) {
        int mid=(l+h)/2,id=vocab_sorted[mid],c=strcmp(w,word(id));
        if(!c) return id;
        if(c<0) h=mid-1; else l=mid+1;
    }
    return 0;
}

// Greedy autoregressive inference. The answers are never retrieved from the guard.
static int generate(char *query,char *response,int *ids) {
    int prompt[15]={1},n=1;
    char *rest=NULL;
    for(char *s=strtok_r(query," ",&rest);s;s=strtok_r(NULL," ",&rest)) {
        if(n>=14) return -1;
        prompt[n]=lookup(s);
        if(!prompt[n++]) return -1;
    }
    prompt[n++]=2;
    for(int i=0;i<n-1;i++) llama_forward(prompt[i],i);
    int prev=2,len=0;
    response[0]=0;
    for(int j=0;j<40 && n-1+j<LLAMA_CTX;j++) {
        float *logits=llama_forward(prev,n-1+j);
        int next=0;
        for(int t=1;t<VOCAB_SIZE;t++) if(logits[t]>logits[next]) next=t;
        ids[j]=next;
        if(next==1) return j+1;
        if(next<3) return -1;
        int k=snprintf(response+len,RESPONSE_MAX-len,"%s%s",j?" ":"",word(next));
        if(k<0 || k>=RESPONSE_MAX-len) return -1;
        len+=k;
        prev=next;
    }
    return -1;
}

static bool approved_answer(char *query,int target,char *response) {
    int ids[40];
    int n=generate(query,response,ids);
    if(n<=1) return false;
    for(int j=0;j<n;j++) if(ids[j]!=approved[target][j]) return false;
    return true;
}

static int intent(const char *text, int *topic) {
    // Match whole terms only. Reject compound or unsupported questions.
#ifdef TUTOR_EN
    static const char *intro[]={"","what is","what is a","what is an","what is the","what are","what s","what s a","what s an",
        "explain","explain a","explain an","explain the","please explain","please define","define","tell me about","describe",
        "how does","how does a","how does an","what does","what does a","what does an","how do","what do"};
    static const char *examples[]={"example","example of","example of a","example of an","example for","an example of",
        "give an example of","give an example for","give me an example of","give me an example of a","give me an example of an",
        "show me an example for","show me an example of","practical example of","application of","where is","how is"};
#else
    static const char *intro[]={"","un","o","ce e","ce este","ce este un","ce este o","ce e un","ce e o",
        "ce inseamna","ce inseamna un","ce inseamna o","cum functioneaza","cum functioneaza un",
        "cum functioneaza o","ce face","ce face un","ce face o","ce rol are","ce rol are un","ce rol are o",
        "la ce foloseste","la ce foloseste un","la ce foloseste o","defineste","descrie","explica",
        "explica mi","explica pe scurt","spune mi despre","ce sunt","descrie un","descrie o"};
    static const char *examples[]={"exemplu","un exemplu","exemplu de","da mi un exemplu de","da un exemplu de",
        "un exemplu pentru","exemplu pentru","da un exemplu pentru","un exemplu de","exemplu cu","da un exemplu cu",
        "unde se foloseste","unde se foloseste un","unde se foloseste o","exemplu practic",
        "da mi o aplicatie pentru","arata un exemplu de","aplicatie","cum se aplica","da mi un exemplu pentru"};
#endif
    for(size_t j=0;j<COUNT(terms);j++) {
        size_t m=strlen(terms[j].name);
        const char *pos=strstr(text,terms[j].name);
        if(!pos || (pos!=text && pos[-1]!=' ')) continue;
        const char *tail=pos+m;
#ifdef TUTOR_EN
        if (*tail && strcmp(tail," briefly") && strcmp(tail," please") &&
            strcmp(tail," work") && strcmp(tail," mean") && strcmp(tail," used") &&
            strcmp(tail," do") && strcmp(tail," used for")) continue;
#else
        if (*tail && strcmp(tail," pe scurt") && strcmp(tail," te rog")) continue;
#endif
        size_t len=pos==text?0:(size_t)(pos-text)-1;
        *topic=terms[j].lesson;
        for(size_t i=0;i<COUNT(intro);i++)
            if(strlen(intro[i])==len && !strncmp(text,intro[i],len)) return 0;
        for(size_t i=0;i<COUNT(examples);i++)
            if(strlen(examples[i])==len && !strncmp(text,examples[i],len)) return 1;
    }
    return -1;
}

bool ask(const char *input,char *response) {
    char query[INPUT_MAX+1],base[INPUT_MAX+1];
    clean(input,query);
    int topic=-1,mode=intent(query,&topic);
    if(mode<0 || strlen(input)>INPUT_MAX) {
        strcpy(response,UNKNOWN);
        return false;
    }
    int target=2*topic+mode;
    if(approved_answer(query,target,response)) return true;
    clean(titles[topic],base);
#ifdef TUTOR_EN
    snprintf(query,sizeof query,"%s%.160s",mode?"example of ":"what is ",base);
#else
    snprintf(query,sizeof query,"%s%.160s",mode?"exemplu de ":"ce este ",base);
#endif
    if(approved_answer(query,target,response)) return true;
    strcpy(response,UNVERIFIED);
    return false;
}
#ifndef ESP_PLATFORM
int main(int argc,char **argv) {
    init_tutor();
    char input[512],response[RESPONSE_MAX];
    bool raw=argc>1 && !strcmp(argv[1],"--raw");
    if(argc>1 && !raw) {
        bool ok=ask(argv[1],response);
        puts(response);
        return ok?0:1;
    }
    while(fgets(input,sizeof input,stdin)) {
        input[strcspn(input,"\r\n")]=0;
        if(raw) {
            int ids[40];char query[INPUT_MAX+1];
            clean(input,query);
            if(generate(query,response,ids)<0) strcpy(response,"<invalid>");
        } else if(!strcmp(input,TOPICS)) {
            for(int j=0;j<lessons();j++) printf("%s%s",j?" | ":"",title(j));
            puts("");fflush(stdout);continue;
        } else ask(input,response);
        puts(response);
        fflush(stdout);
    }
    return 0;
}
#endif
