/*
	Original author of the starter code
    Tanzir Ahmed
    Department of Computer Science & Engineering
    Texas A&M University
    Date: 2/8/20
	
	Please include your Name, UIN, and the date below
	Name: Jaiden Sidhu
	UIN: 533002685
	Date: 9/18/2025
*/
#include "common.h"
#include "FIFORequestChannel.h"

using namespace std;

#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <iostream>
#include <fstream>
#include <cstring>
#include <chrono>
#include <vector>

int main (int argc, char *argv[]) {
	int opt;
	int p = -1;
	double t = 0.0;
	int e = -1;
	
	string filename = "";
	while ((opt = getopt(argc, argv, "p:t:e:f:")) != -1) {
		switch (opt) {
			case 'p':
				p = atoi (optarg);
				break;
			case 't':
				t = atof (optarg);
				break;
			case 'e':
				e = atoi (optarg);
				break;
			case 'f':
				filename = optarg;
				break;
		}
	}

	// 4.1 Run the server as a child process (15 pts)

	pid_t pid = fork();

	if (pid == 0) {
		execl("./server", "server", (char*) NULL);
		perror("execl failed");
		_exit(1);
	}

	usleep(200000);

    FIFORequestChannel chan("control", FIFORequestChannel::CLIENT_SIDE);

	// 4.4 Requesting a New Channel (15 pts)

	auto new_channel = [&](FIFORequestChannel& base) {
		MESSAGE_TYPE m = NEWCHANNEL_MSG;
		base.cwrite(&m, sizeof(m));

		char namebuf[MAX_MESSAGE];
		memset(namebuf, 0, sizeof(namebuf));

		base.cread(namebuf, sizeof(namebuf));
		return new FIFORequestChannel(namebuf, FIFORequestChannel::CLIENT_SIDE);
	};

	// 4.2 Requesting Data Points (15 pts)

	// One data point request
	if (p != -1 && e != -1 && filename.empty()) {
		datamsg d(p, t, e);

		chan.cwrite(&d, sizeof(d));
		double val;

		chan.cread(&val, sizeof(val));
		cout << "For person " << p << ", at time " << t << ", the value of ecg " << e << " is " << val << endl;
	}

	// 1000 data point request

	if (p != -1 && e == -1 && filename.empty()) {
		struct stat st;

		if (stat("received", &st) != 0) {
			mkdir("received", 0755);
		}
		ofstream ofs("received/x1.csv");
		if (!ofs.is_open()) {
			cerr << "Could not open." << endl;
		}
		else {
			ofs << "time,ecg1,ecg2\n";

			for (int i = 0; i < 1000; i++) {
				double ti = i * 0.004;
				double v1, v2;

				datamsg d1(p, ti, 1), d2(p, ti, 2);

				chan.cwrite(&d1, sizeof(d1));
				chan.cread(&v1, sizeof(v1));
				chan.cwrite(&d2, sizeof(d2));
				chan.cread(&v2, sizeof(v2));

				ofs << ti << "," << v1 << "," << v2 << "\n";
			}
			ofs.close();
			cout << "Writing complete." << endl;
		}
	}

	// 4.3 Requesting Files (35 points)

	if (!filename.empty()) {
		struct stat st;

		if (stat("received", &st) != 0) {
			mkdir("received", 0755);
		}

		FIFORequestChannel* fchan = new_channel(chan);

		filemsg fm(0,0);
		int len = sizeof(filemsg) + filename.size() + 1;
		char* req = new char[len];

		memcpy(req, &fm, sizeof(filemsg));
		strcpy(req + sizeof(filemsg), filename.c_str());

		fchan->cwrite(req, len);

		long long filesize;
		fchan->cread(&filesize, sizeof(filesize));

		delete[] req;

		if (filesize > 0) {
			ofstream ofs("received/" + filename, ios::binary);

			const int CHUNK = MAX_MESSAGE - sizeof(filemsg);
			long long offset = 0;
			auto start = chrono::high_resolution_clock::now();

			while (offset < filesize) {
				int bytes = min((long long)CHUNK, filesize - offset);
				filemsg part(offset, bytes);
				int mlen = sizeof(filemsg) + filename.size() + 1;
				char* mreq = new char[mlen];

				memcpy(mreq, &part, sizeof(filemsg));
				strcpy(mreq + sizeof(filemsg), filename.c_str());

				fchan->cwrite(mreq, mlen);

				vector<char> buf(bytes);
				int n = fchan->cread(buf.data(), bytes);
				ofs.write(buf.data(), n);

				offset += n;
				delete[] mreq;
			}

			auto end = chrono::high_resolution_clock::now();
			cout << "Files put in " << filename << " in " << chrono::duration<double>(end-start).count() << "s\n";
		}

		MESSAGE_TYPE qm = QUIT_MSG;
		fchan->cwrite(&qm, sizeof(qm));
		delete fchan;
	}

	// 4.5 Closing Channels (5 pts)

	MESSAGE_TYPE q = QUIT_MSG;
	chan.cwrite(&q, sizeof(q));

	int status;
	waitpid(pid, &status, 0);

	
	// // example data point request
    // char buf[MAX_MESSAGE]; // 256
    // datamsg x(1, 0.0, 1);
	
	// memcpy(buf, &x, sizeof(datamsg));
	// chan.cwrite(buf, sizeof(datamsg)); // question
	// double reply;
	// chan.cread(&reply, sizeof(double)); //answer
	// cout << "For person " << p << ", at time " << t << ", the value of ecg " << e << " is " << reply << endl;
	
    // // sending a non-sense message, you need to change this
	// filemsg fm(0, 0);
	// string fname = "teslkansdlkjflasjdf.dat";
	
	// int len = sizeof(filemsg) + (fname.size() + 1);
	// char* buf2 = new char[len];
	// memcpy(buf2, &fm, sizeof(filemsg));
	// strcpy(buf2 + sizeof(filemsg), fname.c_str());
	// chan.cwrite(buf2, len);  // I want the file length;

	// delete[] buf2;
	
	// // closing the channel    
    // MESSAGE_TYPE m = QUIT_MSG;
    // chan.cwrite(&m, sizeof(MESSAGE_TYPE));
}
