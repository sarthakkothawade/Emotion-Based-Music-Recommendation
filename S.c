#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_INPUT 512
#define PROFILE_FILE "mood_history.txt"

// ---- FIXED: constant mood count ----
#define MOOD_COUNT 6

// ANSI color macros
#define RESET "\033[0m"
#define BOLD "\033[1m"
#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN "\033[36m"

const char *music_categories[] = {
    "Lo-fi / Study Beats",
    "Pop / Upbeat",
    "Classical / Instrumental",
    "EDM / Energetic",
    "Rock / Indie",
    "Ambient / Calm",
    "Chillhop"
};
const int CATEGORY_COUNT = 7;

// Keyword mapping table
typedef struct {
    const char *word;
    int mood_index;
    int weight;
} KeywordEntry;

KeywordEntry keywords[] = {
    {"happy",1,5},{"joy",1,4},{"excited",1,5},{"great",1,3},
    {"energetic",2,5},{"pump",2,4},{"hype",2,4},{"lit",2,3},
    {"sad",3,5},{"down",3,4},{"depressed",3,5},{"lonely",3,4},
    {"calm",0,5},{"relaxed",0,4},{"peace",0,3},{"meditate",0,4},
    {"study",4,5},{"focus",4,5},{"concentrate",4,4},{"work",4,3},
    {"memories",5,3},{"nostalgic",5,4},{"remember",5,2},{"retro",5,3},
    {"bored",3,2},{"tired",3,2},{"stress",3,3},{"anxious",3,4}
};
const int KEYWORD_COUNT = sizeof(keywords)/sizeof(keywords[0]);

const int mood_to_category_pref[][3] = {
    {5,0,2}, {1,3,4}, {3,4,1}, {2,5,6}, {0,2,6}, {6,2,1}
};

// ---- FIXED: q_weights moved outside function and correct ----
double q_weights[8][MOOD_COUNT] = {
    {0,1,0,0,0,0}, // cheerful
    {0,0,1,0,0,0}, // energetic
    {1,0,0,0,0,0}, // calm
    {0,0,0,0,1,0}, // focus
    {0,0,0,1,0,0}, // sad
    {0,0,0,0,0,1}, // nostalgic
    {0,0.8,0.9,0,0,0}, // upbeat
    {1,0,0,0,0.6,0} // instrumental
};

void strtolower(char *s){
    for(;*s;++s)*s=(char)tolower(*s);
}

void clear_stdin(){
    int c;while((c=getchar())!='\n'&&c!=EOF);
}

void print_header(){
    printf(BOLD CYAN"=============================================\n");
    printf("   Emotion-Based Music Recommendation (C)\n");
    printf("=============================================\n"RESET);
}

int safe_int_input(const char *msg,int min,int max){
    int v;
    while(1){
        printf("%s",msg);
        if(scanf("%d",&v)!=1){
            printf(RED"Enter a number.\n"RESET);
            clear_stdin();
            continue;
        }
        clear_stdin();
        if(v<min||v>max){
            printf(RED"Choose between %d-%d.\n"RESET,min,max);
            continue;
        }
        return v;
    }
}

void questions_mode(double mood_scores[MOOD_COUNT]){
    const char *q[8]={
        "1) Cheerful (1-5): ",
        "2) Energetic (1-5): ",
        "3) Calm (1-5): ",
        "4) Focused (1-5): ",
        "5) Sad (1-5): ",
        "6) Nostalgic (1-5): ",
        "7) Want upbeat music? (1-5): ",
        "8) Prefer instrumental? (1-5): "
    };

    for(int i=0;i<8;i++){
        int ans=safe_int_input(q[i],1,5);
        double val=(double)(ans-1)/4.0;
        for(int m=0;m<MOOD_COUNT;m++){
            mood_scores[m]+=val*q_weights[i][m]*100.0;
        }
    }
}

void keyword_mode(const char *input,double mood_scores[MOOD_COUNT]){
    char buf[MAX_INPUT]; strncpy(buf,input,MAX_INPUT); strtolower(buf);
    char token[128]; int p=0;
    for(int i=0;i<=strlen(buf);i++){
        if(isalpha(buf[i])) token[p++]=buf[i];
        else{
            if(p>0){
                token[p]=0;p=0;
                for(int k=0;k<KEYWORD_COUNT;k++)
                    if(strcmp(token,keywords[k].word)==0)
                        mood_scores[keywords[k].mood_index]+=keywords[k].weight*10.0;
            }
        }
    }
}

void recommend_and_print(const char *name,double mood_scores[MOOD_COUNT]){
    const char *mood_names[]={"Calm","Happy","Energetic","Sad","Focused","Nostalgic"};
    int best=0;
    for(int i=1;i<MOOD_COUNT;i++) if(mood_scores[i]>mood_scores[best]) best=i;

    printf(GREEN BOLD"\n=== RESULT for %s ===\n"RESET,name);
    printf(MAGENTA"Detected mood: %s\n"RESET,mood_names[best]);

    int top1=mood_to_category_pref[best][0];
    printf(YELLOW"\nRecommended Playlist: %s\n\n"RESET,music_categories[top1]);

    FILE *f=fopen(PROFILE_FILE,"a");
    if(f){
        fprintf(f,"Name:%s Mood:%s Recommended:%s\n",name,mood_names[best],music_categories[top1]);
        fclose(f);
    }
}

int main(){
    print_header();
    char name[128];
    printf("Enter your name: "); fgets(name,128,stdin);
    name[strcspn(name,"\n")]=0;

    while(1){
        printf(MAGENTA"\n1. Question survey\n2. Keyword input\n3. Both\n4. Show history\n5. Exit\n"RESET);
        int c=safe_int_input("Select: ",1,5);

        if(c==5){ printf(CYAN"Bye! Enjoy :)\n"RESET); break; }
        if(c==4){
            FILE *f=fopen(PROFILE_FILE,"r");
            if(!f){ printf(YELLOW"No history yet.\n"RESET); continue; }
            char line[300];
            printf(BLUE"\n-- History --\n"RESET);
            while(fgets(line,300,f)) printf("%s",line);
            fclose(f); continue;
        }

        double mood_scores[MOOD_COUNT]={0};

        if(c==1||c==3) questions_mode(mood_scores);
        if(c==2||c==3){
            printf(YELLOW"\nDescribe your mood: "RESET);
            char text[MAX_INPUT]; fgets(text,MAX_INPUT,stdin);
            keyword_mode(text,mood_scores);
        }
        recommend_and_print(name,mood_scores);
    }
}
