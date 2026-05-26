#include<stdio.h>
#include<windows.h>
int main (){
    for(int i=0;i<50000;i++){
        printf("%d",i) ;
        Sleep(1000) ;
    }
    return 0 ;
}
