#include <iostream>
#include <vector>
#include <queue>
#include <map>
#include <string>
#include <fstream>
#include <algorithm>
#include <chrono>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

using namespace std;

struct Job {
    int id;
    int left;
    int mid;
    int right;
    int level;
};

struct Report {
    int id;
    int level;
};

vector<int> arr;
queue<Job> job_queue;
queue<Report> report_queue;
pthread_mutex_t job_lock;
sem_t job_available, dispatcher_notify;

map<int, bool> completed;
map<int, pair<int, int>> job_range;
bool finished = false;

void bubble_sort_range(std::vector<int>& arr, int left, int right) {
    int n = right - left + 1;

    for (int i = 0; i < n - 1; ++i) {
        for (int j = left; j < right - i; ++j) {
            if (arr[j] > arr[j + 1]) {
                std::swap(arr[j], arr[j + 1]);
            }
        }
    }
}

void merge_segments(int l, int m, int r) {
    if (l >= r) return;
    vector<int> tmp;
    tmp.reserve(r - l + 1);
    int i = l, j = m + 1;
    while (i <= m && j <= r) {
        tmp.push_back(arr[i] < arr[j] ? arr[i++] : arr[j++]);
    }
    while (i <= m) {
        tmp.push_back(arr[i++]);
    }
    while (j <= r) {
        tmp.push_back(arr[j++]);
    }
    copy(tmp.begin(), tmp.end(), arr.begin() + l);
}

void* worker(void* arg) {
    while (true) {
        sem_wait(&job_available);

        if (finished) {
            break;
        }

        pthread_mutex_lock(&job_lock);
        if (job_queue.empty()) {
            pthread_mutex_unlock(&job_lock);
            continue;
        }
        Job job = job_queue.front();
        job_queue.pop();
        pthread_mutex_unlock(&job_lock);

        if (job.level == 0) {
            bubble_sort_range(arr, job.left, job.right);
        } else {
            merge_segments(job.left, job.mid, job.right);
            if(job.id == 300){
                finished = true;
                for (int i = 0; i < 16; ++i) {
                    sem_post(&job_available);
                }
            }
        }

        pthread_mutex_lock(&job_lock);
        report_queue.push({job.id, job.level});
        pthread_mutex_unlock(&job_lock);
        sem_post(&dispatcher_notify);
    }
    return nullptr;
}

void* dispatcher(void* arg) {
    int n = arr.size();
    int num_initial_segments = 8;
    int seg_size = (n + num_initial_segments - 1) / num_initial_segments;
    int job_id = 0;

    for (int i = 0; i < n; i += seg_size) {
        int r = min(i + seg_size - 1, n - 1);
        pthread_mutex_lock(&job_lock);
        job_queue.push({job_id, i, -1, r, 0});
        pthread_mutex_unlock(&job_lock);
        sem_post(&job_available);
        
        completed[job_id] = false;
        job_range[job_id] = {i, r};
        job_id++;
    }

    int remaining_merges = job_id - 1;

    while (remaining_merges > 0) {
        sem_wait(&dispatcher_notify);

        pthread_mutex_lock(&job_lock);
        if (report_queue.empty()) {
            pthread_mutex_unlock(&job_lock);
            continue;
        }
        Report rep = report_queue.front();
        report_queue.pop();
        pthread_mutex_unlock(&job_lock);

        completed[rep.id] = true;

        int buddy = (rep.id % 2 == 0) ? rep.id + 1 : rep.id - 1;
        if (completed.count(buddy) && completed[buddy]) {
            int left_id = min(rep.id, buddy);
            int right_id = max(rep.id, buddy);

            int left_index = job_range[left_id].first;
            int mid_index = job_range[left_id].second;
            int right_index = job_range[right_id].second;

            int new_id = (rep.id - rep.level * 100) / 2 + (rep.level + 1) * 100;
            pthread_mutex_lock(&job_lock);
            job_queue.push({new_id, left_index, mid_index, right_index, rep.level + 1});
            pthread_mutex_unlock(&job_lock);
            sem_post(&job_available);

            job_range[new_id] = {left_index, right_index};
            completed[new_id] = false;

            completed.erase(rep.id);
            completed.erase(buddy);
            
            remaining_merges--;
        }
    }
    
    return nullptr;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ifstream fin("input.txt");
    if (!fin.is_open()) {
        cerr << "Error: Cannot open input.txt" << endl;
        return 1;
    }
    int n;
    fin >> n;
    vector<int> original_arr(n);
    for (int i = 0; i < n; i++) {
        fin >> original_arr[i];
    }
    fin.close();
    for (int num_threads = 1; num_threads <= 8; num_threads++) {
        arr = original_arr;
        while (!job_queue.empty()) job_queue.pop();
        while (!report_queue.empty()) report_queue.pop();
        completed.clear();
        job_range.clear();
        finished = false;

        pthread_mutex_init(&job_lock, nullptr);
        sem_init(&job_available, 0, 0);
        sem_init(&dispatcher_notify, 0, 0);

        pthread_t dispatch_thread;
        pthread_create(&dispatch_thread, nullptr, dispatcher, nullptr);

        vector<pthread_t> workers(num_threads);
        for (int i = 0; i < num_threads; i++) {
            pthread_create(&workers[i], nullptr, worker, nullptr);
        }

        auto start_time = chrono::high_resolution_clock::now();

        pthread_join(dispatch_thread, nullptr);

        auto end_time = chrono::high_resolution_clock::now();
        chrono::duration<double> elapsed = end_time - start_time;

        cout << "worker thread #" << num_threads << ", elapsed: " << elapsed.count()*1000 << " ms\n";
        for (int i = 0; i < num_threads; i++) {
            pthread_join(workers[i], nullptr);
        }
        
        string filename = "output_" + to_string(num_threads) + ".txt";
        ofstream fout(filename);

        bool is_sorted = true;
        for (size_t i = 0; i < arr.size(); ++i) {
            if (i > 0 && arr[i] < arr[i - 1]) {
                cerr << arr[i - 1] << endl;
                is_sorted = false;
            }
            fout << arr[i] << (i == arr.size() - 1 ? "" : " ");
        }
        fout.close();
        
        pthread_mutex_destroy(&job_lock);
        sem_destroy(&job_available);
        sem_destroy(&dispatcher_notify);
    }

    return 0;
}