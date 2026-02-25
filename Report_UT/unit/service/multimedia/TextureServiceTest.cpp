#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "service/multimedia/TextureService.h"
#include "mocks/FFmpegMock.h"
#include "mocks/OpenGLMock.h"
#include <vector>

using namespace Service;
using namespace testing;

class TextureServiceTest : public Test {
protected:
    NiceMock<MockFFmpeg> mockFFmpeg;
    NiceMock<MockOpenGL> mockOpenGL;
    TextureService* service;

    // Fake structs
    AVFormatContext* fakeFmtCtx = nullptr;
    AVIOContext* fakeAvioCtx = nullptr;
    AVCodec* fakeCodec = nullptr;
    AVCodecContext* fakeCodecCtx = nullptr;
    AVStream* fakeStream = nullptr;
    AVPacket* fakePacket = nullptr;
    AVFrame* fakeFrame = nullptr;
    AVFrame* fakeFrameRGB = nullptr;

    void SetUp() override {
        g_mockFFmpeg = &mockFFmpeg;
        g_mockOpenGL = &mockOpenGL;
        service = new TextureService();

        fakeFmtCtx = new AVFormatContext();
        fakeAvioCtx = new AVIOContext();
        fakeAvioCtx->buffer = (unsigned char*)malloc(4096);
        fakeCodec = new AVCodec();
        fakeCodecCtx = new AVCodecContext();
        fakeStream = new AVStream();
        fakeStream->codecpar = new AVCodecParameters();
        fakeStream->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
        fakeStream->codecpar->codec_id = AV_CODEC_ID_PNG;
        
        fakePacket = new AVPacket();
        fakeFrame = new AVFrame();
        fakeFrame->width = 100;
        fakeFrame->height = 100;
        fakeFrameRGB = new AVFrame();

        // Alloc/Free defaults
        ON_CALL(mockFFmpeg, av_malloc(_)).WillByDefault(Invoke([](size_t s){ return malloc(s); }));
        ON_CALL(mockFFmpeg, av_free(_)).WillByDefault(Invoke([](void* p){ free(p); }));
        ON_CALL(mockFFmpeg, av_packet_alloc()).WillByDefault(Return(fakePacket));
        ON_CALL(mockFFmpeg, av_frame_alloc())
            .WillByDefault(Invoke([]() { return new AVFrame(); }));
        ON_CALL(mockFFmpeg, av_image_get_buffer_size(_,_,_,_)).WillByDefault(Return(100*100*4));
        
        // Setup successful flow by default for helpers
        // ...
    }

    void TearDown() override {
        delete service;
        g_mockFFmpeg = nullptr;
        g_mockOpenGL = nullptr;

        delete fakeFmtCtx;
        // fakeAvioCtx internal buffer freed by av_free call if logic works, but here we manage
        // if the code calls av_free(avio_ctx->buffer), it calls our mock av_free which calls free.
        // fakeAvioCtx itself is also freed. 
        // We should be careful not to double free if the service does it.
        // For test safety, we can rely on mock expectations to verify free/delete interaction.
        // We just delete remaining fakes that weren't ownership-transferred or deleted.
        
        delete fakeCodec;
        delete fakeCodecCtx;
        delete fakeStream->codecpar;
        delete fakeStream;
        delete fakePacket;
        // fakeFrame/fakeFrameRGB managed by av_frame_free mock or manually
    }
};

TEST_F(TextureServiceTest, Initialize) {
    EXPECT_TRUE(service->initialize());
}

TEST_F(TextureServiceTest, CreateTexture_Success) {
    std::vector<uint8_t> data = {1, 2, 3, 4};

    EXPECT_CALL(mockFFmpeg, av_malloc(4096)).WillOnce(Return(malloc(4096)));
    EXPECT_CALL(mockFFmpeg, avio_alloc_context(_, _, _, _, _, _, _))
        .WillOnce(Return(fakeAvioCtx));

    EXPECT_CALL(mockFFmpeg, avformat_alloc_context()).WillOnce(Return(fakeFmtCtx));
    EXPECT_CALL(mockFFmpeg, avformat_open_input(_, _, _, _)).WillOnce(Return(0));
    EXPECT_CALL(mockFFmpeg, avformat_find_stream_info(_, _)).WillOnce(Return(0));

    // Stream Setup
    fakeFmtCtx->nb_streams = 1;
    fakeFmtCtx->streams = &fakeStream; // Dangerous pointer usage, but for mocks ok ? 
    // Wait, streams is AVStream**, so array of pointers.
    AVStream* streams[] = {fakeStream};
    fakeFmtCtx->streams = streams;

    EXPECT_CALL(mockFFmpeg, avcodec_find_decoder(_)).WillOnce(Return(fakeCodec));
    EXPECT_CALL(mockFFmpeg, avcodec_alloc_context3(_)).WillOnce(Return(fakeCodecCtx));
    EXPECT_CALL(mockFFmpeg, avcodec_parameters_to_context(_, _)).WillOnce(Return(0));
    EXPECT_CALL(mockFFmpeg, avcodec_open2(_, _, _)).WillOnce(Return(0));

    // Decoding loop
    EXPECT_CALL(mockFFmpeg, av_frame_alloc()) // called twice (frame, frameRGB)
        .WillOnce(Return(fakeFrame))
        .WillOnce(Return(fakeFrameRGB));

    EXPECT_CALL(mockFFmpeg, av_read_frame(_, _))
        .WillOnce(Invoke([this](AVFormatContext*, AVPacket* pkt) {
            pkt->stream_index = 0;
            return 0; 
        }))
        .WillOnce(Return(-1)); // EOF or just stop after 1 frame

    EXPECT_CALL(mockFFmpeg, avcodec_send_packet(_, _)).WillOnce(Return(0));
    EXPECT_CALL(mockFFmpeg, avcodec_receive_frame(_, _)).WillOnce(Return(0));

    // Convert
    EXPECT_CALL(mockFFmpeg, sws_getContext(_, _, _, _, _, _, _, _, _, _))
        .WillOnce(Return((SwsContext*)0x1));
    EXPECT_CALL(mockFFmpeg, sws_scale(_, _, _, _, _, _, _)).WillOnce(Return(100));
    EXPECT_CALL(mockFFmpeg, sws_freeContext(_));

    // OpenGL
    EXPECT_CALL(mockOpenGL, glGenTextures(1, _))
        .WillOnce(Invoke([](GLsizei, GLuint* tex) { *tex = 123; }));
    
    EXPECT_CALL(mockOpenGL, glBindTexture(GL_TEXTURE_2D, 123));
    EXPECT_CALL(mockOpenGL, glTexParameteri(_, _, _)).Times(4);
    EXPECT_CALL(mockOpenGL, glTexImage2D(_, _, _, _, _, _, _, _, _));

    // Cleanup expectations
    EXPECT_CALL(mockFFmpeg, av_packet_free(_));
    EXPECT_CALL(mockFFmpeg, av_frame_free(_)).Times(2);
    EXPECT_CALL(mockFFmpeg, avcodec_free_context(_));
    EXPECT_CALL(mockFFmpeg, avformat_close_input(_));
    EXPECT_CALL(mockFFmpeg, av_free(_)).Times(AtLeast(1));

    unsigned int tex = service->createTextureFromData(data.data(), data.size());
    EXPECT_EQ(tex, 123u);
}

TEST_F(TextureServiceTest, CreateTexture_Fail_NullData) {
    EXPECT_EQ(service->createTextureFromData(nullptr, 100), 0u);
    EXPECT_EQ(service->createTextureFromData((uint8_t*)1, 0), 0u);
}

TEST_F(TextureServiceTest, CreateTexture_Fail_AvioAlloc) {
    std::vector<uint8_t> data(10);
    EXPECT_CALL(mockFFmpeg, av_malloc(4096)).WillOnce(Return(nullptr));
    // Or if malloc succeeds but avio_alloc fails
    // Here code checks malloc first.
    EXPECT_EQ(service->createTextureFromData(data.data(), data.size()), 0u);
}

TEST_F(TextureServiceTest, CreateTexture_Fail_AvioAllocContext) {
    std::vector<uint8_t> data(10);
    EXPECT_CALL(mockFFmpeg, av_malloc(4096)).WillOnce(Return(malloc(4096)));
    EXPECT_CALL(mockFFmpeg, avio_alloc_context(_, _, _, _, _, _, _)).WillOnce(Return(nullptr));
    EXPECT_CALL(mockFFmpeg, av_free(_)); // av_free(avio_ctx_buffer)
    
    EXPECT_EQ(service->createTextureFromData(data.data(), data.size()), 0u);
}

TEST_F(TextureServiceTest, CreateTexture_Fail_OpenInput) {
    std::vector<uint8_t> data(10);
    EXPECT_CALL(mockFFmpeg, av_malloc(4096)).WillRepeatedly(Return(malloc(4096)));
    EXPECT_CALL(mockFFmpeg, avio_alloc_context(_,_,_,_,_,_,_)).WillOnce(Return(fakeAvioCtx));
    EXPECT_CALL(mockFFmpeg, avformat_alloc_context()).WillOnce(Return(fakeFmtCtx));
    
    EXPECT_CALL(mockFFmpeg, avformat_open_input(_,_,_,_)).WillOnce(Return(-1));
    EXPECT_CALL(mockFFmpeg, av_free(_)).Times(AtLeast(1));
    
    EXPECT_EQ(service->createTextureFromData(data.data(), data.size()), 0u);
}

TEST_F(TextureServiceTest, CreateTexture_Fail_StreamInfo) {
    std::vector<uint8_t> data(10);
    EXPECT_CALL(mockFFmpeg, av_malloc(4096)).WillRepeatedly(Return(malloc(4096)));
    EXPECT_CALL(mockFFmpeg, avio_alloc_context(_,_,_,_,_,_,_)).WillOnce(Return(fakeAvioCtx));
    EXPECT_CALL(mockFFmpeg, avformat_alloc_context()).WillOnce(Return(fakeFmtCtx));
    EXPECT_CALL(mockFFmpeg, avformat_open_input(_,_,_,_)).WillOnce(Return(0));
    
    EXPECT_CALL(mockFFmpeg, avformat_find_stream_info(_, _)).WillOnce(Return(-1));
    EXPECT_CALL(mockFFmpeg, avformat_close_input(_));
    
    EXPECT_EQ(service->createTextureFromData(data.data(), data.size()), 0u);
}

TEST_F(TextureServiceTest, CreateTexture_Fail_NoVideo) {
    std::vector<uint8_t> data(10);
    EXPECT_CALL(mockFFmpeg, av_malloc(4096)).WillRepeatedly(Return(malloc(4096)));
    EXPECT_CALL(mockFFmpeg, avio_alloc_context(_,_,_,_,_,_,_)).WillOnce(Return(fakeAvioCtx));
    EXPECT_CALL(mockFFmpeg, avformat_alloc_context()).WillOnce(Return(fakeFmtCtx));
    EXPECT_CALL(mockFFmpeg, avformat_open_input(_,_,_,_)).WillOnce(Return(0));
    EXPECT_CALL(mockFFmpeg, avformat_find_stream_info(_, _)).WillOnce(Return(0));
    
    fakeFmtCtx->nb_streams = 0;
    
    EXPECT_CALL(mockFFmpeg, avformat_close_input(_));
    
    EXPECT_EQ(service->createTextureFromData(data.data(), data.size()), 0u);
}

TEST_F(TextureServiceTest, CreateTexture_Fail_CodecOpen) {
    std::vector<uint8_t> data(10);
    EXPECT_CALL(mockFFmpeg, av_malloc(4096)).WillRepeatedly(Return(malloc(4096)));
    EXPECT_CALL(mockFFmpeg, avio_alloc_context(_,_,_,_,_,_,_)).WillOnce(Return(fakeAvioCtx));
    EXPECT_CALL(mockFFmpeg, avformat_alloc_context()).WillOnce(Return(fakeFmtCtx));
    EXPECT_CALL(mockFFmpeg, avformat_open_input(_,_,_,_)).WillOnce(Return(0));
    EXPECT_CALL(mockFFmpeg, avformat_find_stream_info(_, _)).WillOnce(Return(0));
    
    fakeFmtCtx->nb_streams = 1;
    AVStream* streams[] = {fakeStream};
    fakeFmtCtx->streams = streams;
    
    EXPECT_CALL(mockFFmpeg, avcodec_find_decoder(_)).WillOnce(Return(fakeCodec));
    EXPECT_CALL(mockFFmpeg, avcodec_alloc_context3(_)).WillOnce(Return(fakeCodecCtx));
    EXPECT_CALL(mockFFmpeg, avcodec_parameters_to_context(_,_)).WillOnce(Return(0));
    
    EXPECT_CALL(mockFFmpeg, avcodec_open2(_,_,_)).WillOnce(Return(-1));
    
    EXPECT_CALL(mockFFmpeg, avcodec_free_context(_));
    EXPECT_CALL(mockFFmpeg, avformat_close_input(_));
    
    EXPECT_EQ(service->createTextureFromData(data.data(), data.size()), 0u);
}
