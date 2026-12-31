#include "stdafx.h"
#include <string>
#include <iostream>
#include <assert.h>
#include <system_error>
#include "MessageThread.h"
#include "../P3DCommon/Network.h"



MessageThread::MessageThread(CommandInterpreter* interpreter, unsigned short port)
	: pInterpreter(interpreter)
	, port(port)
	, Thread(false)  // Don't start yet.
{
	assert(interpreter);
	assert(port != 0);
}


MessageThread::~MessageThread()
{
}

// Nothing may escape from here, as it would end the program. If the port can't be used, perhaps
// because another program has it, then keep trying.
unsigned MessageThread::run()
{
	static const int RETRY_TIME = 5000; // ms
	std::string problem;
	while (running()) {
		try {
			UDPSocket socket;
			socket.bind(port);
			if (!problem.empty()) {
				pInterpreter->logInfo("UDP messages are being received again");
				problem.clear();
			}
			receive(socket);
		}
		catch (const std::exception& ex) {
			if (problem != ex.what()) { // only once, however long it lasts
				problem = ex.what();
				pInterpreter->logError("Can't receive UDP messages on port " + std::to_string(port) + ": " + problem);
			}
			for (int waited = 0; waited < RETRY_TIME && running(); waited += 100) {
				::Sleep(100);
			}
		}
	}
	return 0;
}

void MessageThread::receive(UDPSocket& socket)
{
	// Takes a single URL like string and splits it into path and params as if it had
	// come from a HTTP request rather than a UDP packet.
	while (running()) {
		char buff[512];
		try {
			if (!socket.waitForData(100)) continue; // so that it notices when it's told to stop
			socket.recvFrom(buff, sizeof(buff));
		}
		catch (const std::system_error& ex) {
			if (ex.code().value() != WSAEMSGSIZE) throw;
			pInterpreter->logError("Ignored a UDP message that was too long");
			continue;
		}

		std::string msg(buff);
		std::string cmd;
		std::string param;
		size_t pos = msg.find('?');
		if (pos == std::string::npos) {
			cmd = msg;
			param = "";
		} else {
			cmd = msg.substr(0, pos);
			param = msg.substr(pos + 1);
		}

		// Replace any pipe or : characters with slash to make early UDP messsages more webby
		// allows pipe separator in UDP messages
		replace(cmd, '|', '/');
		replace(cmd, ':', '/');

		process(cmd, param);
	}
}



// Replace any "from" chars in target with "to" chars. Returns the passed target string.
std::string& MessageThread::replace(std::string& target, char from, char to)
{
	size_t pos = target.find_first_of(from);
	while (pos != std::string::npos) {
		target[pos] = to;
		pos = target.find_first_of(from, pos);
	}
	return target;
}

void MessageThread::process(const std::string & cmd, const std::string & params)
{
	std::string output;
	pInterpreter->process(cmd, params, output);
	// UDP has no back channel so just write output to stdout.
	std::cout << output << std::endl;
}

