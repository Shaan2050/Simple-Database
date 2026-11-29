#include <stdio.h>

void sortedInsertion(int number, int* numbers){
    int i = 0;
    while(number > numbers[i] && i < 6){
        i++;
    }
    // Shift elements to the right
    for(int j = 5; j > i; j--){
        numbers[j] = numbers[j-1];
    }
    numbers[i] = number;
}

int main(){
    int numbers[] = {2,7,8,10,11,15};
    printf("Before insertion: ");
    for(int i = 0; i < 6; i++){
        printf("%d ", numbers[i]);
    }
    sortedInsertion(5, numbers);
    printf("\nAfter insertion: ");
    for(int i = 0; i < 6; i++){
        printf("%d ", numbers[i]);
    }
    return 0;
}