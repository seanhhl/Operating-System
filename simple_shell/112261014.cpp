#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <unistd.h>   
#include <sys/wait.h> 
#include <signal.h>   

using namespace std;

int main() {
    signal(SIGCHLD, SIG_IGN);

    string line;
    stringstream ss;
    

    while (true) {
        cout << "> ";
        if (!getline(cin, line)) {
            break;  // EOF
        }
        ss.str("");
        ss.clear();
        ss << line;
        vector<string> tokens;
        string token;
        while (ss >> token) {
            tokens.push_back(token);
        }

        if (tokens.empty()) continue;

        if (tokens[0] == "exit") {
            break;
        }

        bool wait_for_child = true;
        if (tokens.back() == "&") {
            wait_for_child = false;
            tokens.pop_back();
        }

        vector<char*> args;
        for (auto &it : tokens) {
            char* tmp = const_cast<char*>(it.c_str());
            args.push_back(tmp);
        }
        args.push_back(nullptr);

        pid_t pid = fork();
        if (pid < 0) {
            fprintf(stderr, "Fork Failed\n");
            exit(-1);
        }
        else if (pid == 0) {
            if (execvp(args[0], args.data()) == -1) {
                fprintf(stderr, "Execvp Failed\n");
            }
            exit(1);
        }
        else {
            if (wait_for_child) {
                wait(NULL);
            }
        }
    }

    return 0;
}
