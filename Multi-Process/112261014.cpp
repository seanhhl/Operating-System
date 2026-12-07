#include<iostream>
#include<unistd.h>
#include<sys/ipc.h>
#include<sys/shm.h>
#include<sys/wait.h>
#include<sys/time.h>

using namespace std;

int N;
unsigned int *ma, *mc;

unsigned int ElementMult(int row, int col){
    unsigned int sum = 0;
    for(int i = 0; i < N; i++){
        sum += ma[row * N + i] * ma[i * N + col];
    }
    return sum;
}

void ParallelMult (int num_proc){
    pid_t pid;
    for (int i = 0; i < num_proc; i++) {
        pid = fork();
        if (pid == 0) {
            int start = i * (N / num_proc);
            int end;
            if(i == num_proc - 1){
                end = N;
            }else{
                end = (i + 1) * (N / num_proc);
            }

            for(int row = start; row < end; row++){
                for(int col = 0; col < N; col++){
                    mc[row * N + col] = ElementMult(row, col);
                }
            }
            shmdt(mc);
            exit(0);
        }
    }
    return;
}

int main(){
    cout << "Input the matrix dimension: ";
    cin >> N;
    int ma_id = shmget(IPC_PRIVATE, sizeof(int) * N * N, IPC_CREAT | 0600);
    int mc_id = shmget(IPC_PRIVATE, sizeof(int) * N * N, IPC_CREAT | 0600);
    ma = (unsigned int*) shmat(ma_id, NULL, 0);
    mc = (unsigned int*) shmat(mc_id, NULL, 0);

    int cnt = 0;
    for(int i = 0; i < N; i++){
        for(int j = 0; j < N; j++){
            ma[i * N + j] = cnt++;
        }
    }

    for(int num_p = 1; num_p <= 16; num_p++){
        cout << "Multiplying matrices using " << num_p << " processes\n";
        timeval t_start, t_end;
        gettimeofday(&t_start, NULL);

        ParallelMult(num_p);
        while (wait(NULL) > 0);

        gettimeofday(&t_end, NULL);
        double elapsed = (t_end.tv_sec - t_start.tv_sec) +
                        (t_end.tv_usec - t_start.tv_usec) / 1000000.0;
        unsigned int checksum = 0;
        for(int i = 0; i < N*N; i++){
            checksum += mc[i];
        }
        cout << "Elapsed time: " << elapsed << " sec, Checksum: " << checksum << "\n";
    }
        
    shmdt(ma);
    shmdt(mc);
    shmctl(ma_id, IPC_RMID, NULL);
    shmctl(mc_id, IPC_RMID, NULL);
}


