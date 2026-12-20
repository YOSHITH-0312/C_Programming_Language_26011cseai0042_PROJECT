#include<stdio.h>
#include<string.h>

typedef struct{
    int seatNumber;
    char passengerName[40];
    int age;
    int isBooked;
}seat;
int main(){
 int seats[40]={0};
 seat seatDetails[40];
 int choice;

 do{
    printf("\n1. Book a available seat\n2. Cancel a booked seat by its seat number\n3.search a seat by its passenger name\n4. print a visual seat map\n5. Exit\n");
    printf("Enter your choice: ");
    scanf("%d",&choice);
    if(choice==1){
        printf("These are the available seats: ");
        for(int i=0;i<40;i++){
            if(seats[i]==0){
                printf("%d ",i+1);
            }
        }
    
    printf("\nEnter the seat number you want to book: ");
    int seatN;
    scanf("%d",&seatN);
    if(seatN<1 || seatN>40){
        printf("Invalid seat number!\n");
    }
    else if(seats[seatN-1]==1){
        printf("Seat is already booked!\n");
        continue;
    }
    else {

        printf("Enter passenger name: ");
        scanf(" %[^\n]",seatDetails[seatN-1].passengerName);
        printf("Enter passenger age: ");
        scanf("%d",&seatDetails[seatN-1].age);
        seatDetails[seatN-1].seatNumber=seatN;
        seatDetails[seatN-1].isBooked=1;
        seats[seatN-1]=1;
        printf("Seat booked successfully!\n");
    }
    }
    else if(choice==2){
        printf("Enter the seat number you want to cancel: ");
        int seatN;
        scanf("%d",&seatN);
        if(seatN<1 || seatN>40){
            printf("Invalid seat number!\n");
        }
        else if(seats[seatN-1]==0){
            printf("Seat is not booked yet!\n");
            continue;
        }
        else{
            seats[seatN-1]=0;
            seatDetails[seatN-1].isBooked=0;
            printf("Seat cancelled successfully!\n");
        }
    }
    else if(choice==3){
        printf("Enter the passenger name you want to search: ");
        char name[40];
        scanf(" %[^\n]",name);
        int found=0;
        for(int i=0;i<40;i++){
            if(seatDetails[i].isBooked==1 && strcmp(seatDetails[i].passengerName,name)==0){
                printf("Passenger %s has booked seat number %d\n",name,seatDetails[i].seatNumber);
                found=1;
                break;
            }
        }
        if(found==0){
            printf("Passenger %s has not booked any seat\n",name);
        }
    }
    else if(choice==4){
        printf("\nVisual Seat Map:\n");
        for(int i=0;i<40;i++){
            if(seats[i]==1){
                printf("[X] ");
            }
            else{
                printf("[ ] ");
            }
            if((i+1)%10==0){
                printf("\n");
            }
        }
        printf("THE SEAT MAP IS DISPLAYED ABOVE AND THE SEATS ARE DISPLAYED AS [X] FOR BOOKED AND [ ] FOR AVAILABLE\n");
        printf("THE BUD IS FACING THE SCREEN AND THE SEATS ARE DISPLAYED AS 1 TO 40 FROM LEFT TO RIGHT\n");
    }
    else if(choice==5){
        printf("Exiting the program...\n");
    }
    else{
        printf("Invalid choice! Please enter a valid option.\n");
    
    }

    }while(choice!=5);
 }
