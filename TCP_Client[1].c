/* Don't forget to include "wsock32" in the library list. */

#include <winsock.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <assert.h>
#include <stdbool.h>

static int requestCounter = 1;
static float rttArray[30][2] = {0};     // 2d array to hold RTT of all client requests
static double httpVersion;

void getHttpVersion(char *IP, int port);
void getServer();


// the checkForAnError function checks if there was an error and handles it accordingly
// @ params
// bytesResult = send/receive function result
// ErrorAt = string stating if it was receive or send function
// socket = the socket to close in case there was an error.

bool checkForAnError(int bytesResult, char* ErrorAt, SOCKET socket){
    if (SOCKET_ERROR == bytesResult) {
        int errorCode = WSAGetLastError();
        printf("File Client: Error at %s(): ",ErrorAt);
        printf("%d \n", errorCode);
        closesocket(socket);
        WSACleanup();
        return true;
    }
    return false;
}


int stringToInt(char str[]){
    int i=0,sum=0;

    while(str[i]!='\0'){
             sum = sum*10 + (str[i] - 48);
             i++;
         }
    return sum;
    }



void initiate(SOCKET connSocket, char* sendBuff){

        int bytesSent = 0;
        int bytesRecv = 0;
        char lengthBuff[255];
        char *recvBuff;
        int dataExpectedLength;
        LARGE_INTEGER frequency,performanceCountStart,performanceCountEnd;
        double duration;

        if (!QueryPerformanceFrequency(&frequency)) {
            printf("High-resolution performance counter not supported.\n");
            return;
        }
        printf("Sending request : %s\n", sendBuff);

        bytesSent = send(connSocket, sendBuff, (int) strlen(sendBuff), 0);
        if (checkForAnError(bytesSent,"send",connSocket)){
            return;
        }
        QueryPerformanceCounter(&performanceCountStart);
        bytesRecv = recv(connSocket, lengthBuff, 255, 0);
        if (checkForAnError(bytesRecv,"recvData",connSocket)){
            return;
        }
        lengthBuff[bytesRecv] = '\0';

        printf("\nRecieving data length from server...");
        dataExpectedLength = stringToInt(lengthBuff);

        printf("\nAllocating memory for the data...");
        recvBuff = (char *)malloc (dataExpectedLength + 1);


        bytesRecv = recv(connSocket, recvBuff, dataExpectedLength, 0);
        if (checkForAnError(bytesRecv,"recvData",connSocket)){
            return;
        }
        if(bytesRecv == 0){
            closesocket(connSocket);
            WSACleanup();
            return;
        }

        QueryPerformanceCounter(&performanceCountEnd);

        recvBuff[bytesRecv] = '\0'; // Null-terminate the received data

        printf("\nRecieved from server: \n%s ",recvBuff);
        duration = (double)(performanceCountEnd.QuadPart - performanceCountStart.QuadPart) / frequency.QuadPart;
        printf("\nTotal time to process request number (%d) : %.6f seconds", requestCounter, duration);
        fflush(stdin);

        free(recvBuff);
        recvBuff = NULL; // Reset pointer
        memset(lengthBuff, 0, 255);
        rttArray[requestCounter-1][0] = requestCounter;
        rttArray[requestCounter-1][1] = duration;
        requestCounter++;

        printf("\n_________________________________\n");

}

SOCKET connectToServer(char *IP, int port){

	WSADATA wsaData;
	if (NO_ERROR != WSAStartup(MAKEWORD(2, 0), & wsaData)) {
		printf("File Client: Error at WSAStartup()\n");
	}

	// Client side:
	// Create a socket and connect to an internet address.

	SOCKET connSocket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (INVALID_SOCKET == connSocket) {
		printf("File Client: Error at socket(): ");
		printf("%d", WSAGetLastError());
		WSACleanup();
		return;
	}

	// For a client to communicate on a network, it must connect to a server.
	// Need to assemble the required data for connection in sockaddr structure.
	// Create a sockaddr_in object called server.
	// insert the server IP and port

	struct sockaddr_in server;
	memset( & server, 0, sizeof(server));
	server.sin_family = AF_INET;
	server.sin_addr.s_addr = inet_addr(IP);
	server.sin_port = htons(port);

	// Connect to server.

	// The connect function establishes a connection to a specified network
	// address. The function uses the socket handler, the sockaddr structure
	// (which defines properties of the desired connection) and the length of
	// the sockaddr structure (in bytes).
	if (SOCKET_ERROR == connect(connSocket, (SOCKADDR * ) & server, sizeof(server))) {
		printf("File Client: Error at connect(): ");
		printf("%d", WSAGetLastError());
		closesocket(connSocket);
		WSACleanup();
        return;

	}
	printf("TCP Connection established successfully.\n");

	return connSocket;



}

void getServerProtocol_0(char *IP, int port, double httpVersion){

    char option = '0';
    boolean connectionEstablished = false;
    SOCKET connSocket;

	while (option != '4') {

        char fileName[255];     // assuming file name cannot exceed 255 chars
        char *sendBuff;         // data that will be sent through the socket
        int n = 1;          // reset default number of requests per command
        float totalRTT = 0;
        float average = 0;

        printf("\nPlease insert an option :\n");
        printf("\n 1 : View file data");
        printf("\n 2 : Send multiple requests");
        printf("\n 3 : Get RTT details.");
        printf("\n 4 : Return.");
        printf("\n Your option : ");
        scanf(" %c", & option);

        switch(option){
            case '1':
                        printf("\nPlease type file name : ");
                        scanf(" %s", fileName);
                        sendBuff = (char *) malloc(strlen(fileName)+1);
                        strcpy(sendBuff, fileName);
                        break;
            case '2':
                        while (1) {
                            printf("Choose the number of requests to send: ");

                            // Validate the input for an integer
                            if (scanf(" %d", &n) != 1) {
                                printf("Invalid input. Please enter an integer value.\n");

                                // Clear the input buffer to avoid infinite loops
                                while (getchar() != '\n');
                                continue;
                            }

                            if (n <= 0) {
                                printf("Please enter a positive integer.\n");
                                continue;
                            }

                            break;
                        }
                        printf("\nPlease type file name : ");
                        scanf(" %s", fileName);

                        sendBuff = (char *) malloc(strlen(fileName)+1);
                        strcpy(sendBuff, fileName);
                        break;
            case '3':
                        printf("\nDisplaying RTT of all requests : ");
                        for(int i=0;i<requestCounter-1;i++){
                            totalRTT +=rttArray[i][1];
                            printf("\nRequest number (%d) RTT : %.6f" , (int)rttArray[i][0],rttArray[i][1]);
                        }
                        average = totalRTT/(requestCounter-1);
                        printf("\nAverage RTT of all requests : %.6f",average);
                        fflush(stdin);
                        continue;

            case '4':
                        if(connectionEstablished == true)
                        closesocket(connSocket);
                        WSACleanup();
                        getHttpVersion(IP , port);

                        return;
            default:
                        printf("\n *-*-* Please enter a valid option only. *-*-*\n");
                        fflush(stdin);
                        continue;
        }


        if(httpVersion == 1.1 && connectionEstablished == false){
            connSocket = connectToServer(IP, port);
            connectionEstablished = true;
        }

        if (httpVersion == 1.1 && connectionEstablished == true)
            while(n>0){
                initiate(connSocket, sendBuff);
                n--;
                }

        if(httpVersion == 1.0){
            if(connectionEstablished == true){
                closesocket(connSocket);
                WSACleanup();
                }
            while(n>0){
                        connSocket = connectToServer(IP, port);
                        initiate(connSocket, sendBuff);
                        n--;
                        closesocket(connSocket);
                        WSACleanup();
                    }
        }

        fflush(stdin);
        free(sendBuff);
        sendBuff = NULL; // Reset pointer
	}
}



void getHttpVersion(char *IP, int port){

    char choice = '0';
    printf("Choose HTTP version to send requests with:\n");

    while(choice != '1' || choice != '2' || choice != '3'){
    printf("1. HTTP - 1.0\n");
    printf("2. HTTP - 1.1\n");
    printf("3. Return.\n");
    printf("Enter your choice: ");
    scanf(" %c", &choice);

    switch(choice){
        case '1':
                    httpVersion = 1.0;
                    getServerProtocol_0(IP, port, httpVersion);
                    break;
        case '2':
                    httpVersion = 1.1;

                    getServerProtocol_0(IP, port, httpVersion);
                    break;
        case '3':
                    printf("\nReturning to server selection menu...\n");
                    getServer();
                    break;
        default:
                    printf("\n *-*-* Please enter a valid option only. *-*-*\n");
                    fflush(stdin);
                    continue;
        }
    }

}



void getServer(){

    printf("Displaying available servers : \n");


    char choice = '0';

    while(choice != '1' || choice != '2'){

        printf("1. Files server , IP - 127.0.0.1, Port - 27015\n");
        printf("2. Exit.\n");
        printf("Enter your choice: ");

        scanf(" %c", &choice);

        switch(choice){
            case '1':
                        getHttpVersion("127.0.0.1",27015);
                        break;
            case '2':
                        printf("Closing client code...");
                        Sleep(10);
                        exit(0);
                        break;
            default:
                        printf("\n *-*-* Please enter a valid option only. *-*-*\n");
                        fflush(stdin);
                        continue;
            }
    }
}


void main() {

    getServer();

}
