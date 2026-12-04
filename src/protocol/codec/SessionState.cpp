#include "protocol/codec/SessionState.hpp"

#include "utils/Common.hpp"

void ttrace::protocol::codec::SessionState::initCompression() {
	endCompression();
	compressionClientToServer.initialize();
	compressionServerToClient.initialize();
}

void ttrace::protocol::codec::SessionState::endCompression() {
	compressionClientToServer.finalize();
	compressionServerToClient.finalize();
}
