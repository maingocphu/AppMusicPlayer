#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "service/multimedia/VideoDecoder.h"
#include <vector>
#include <cstring>
#include "mocks/FFmpegMock.h"

using namespace Service;
using namespace testing;

// ============================================================================
// TEST FIXTURE
// ============================================================================

class VideoDecoderTest : public Test {
protected:
    NiceMock<MockFFmpeg> mockFFmpeg;
    VideoDecoder* decoder;
    
    // Fake structs to manage memory
    AVFormatContext* fakeFmtCtx = nullptr;
    AVStream* fakeVideoStream = nullptr;
    AVStream* fakeAudioStream = nullptr;
    AVCodecContext* fakeCodecCtx = nullptr;
    AVCodecContext* fakeAudioCodecCtx = nullptr;
    AVCodec* fakeCodec = nullptr;
    AVFrame* fakeVideoFrame = nullptr;
    AVFrame* fakeFrameRGB = nullptr;
    AVPacket* fakePacket = nullptr;
    SwsContext* fakeSwsCtx = nullptr;
    
    // Real buffers for memcpy
    std::vector<uint8_t> realRgbBuffer;

    void SetUp() override {
        g_mockFFmpeg = &mockFFmpeg;
        decoder = new VideoDecoder();
        
        realRgbBuffer.resize(640 * 480 * 4); // Sufficient size
        
        // Allocate basics
        fakeFmtCtx = new AVFormatContext();
        fakeFmtCtx->nb_streams = 0;
        
        fakeCodec = new AVCodec();
        fakeCodecCtx = new AVCodecContext();
        fakeCodecCtx->width = 640;
        fakeCodecCtx->height = 480;
        
        fakeVideoFrame = new AVFrame();
        fakeFrameRGB = new AVFrame();
        fakePacket = new AVPacket();
        fakeSwsCtx = (SwsContext*)0x1234;
        
        fakePacket = new AVPacket();
        fakeSwsCtx = (SwsContext*)0x1234;
        
        // Default actions for mocks to behave like real library
        ON_CALL(mockFFmpeg, avformat_close_input(_))
            .WillByDefault(Invoke([](AVFormatContext** s) {
                if(s && *s) {
                    // In real lib, this frees memory. Here we just null it to prevent double free logic
                    // The actual memory is managed by us in TearDown
                    *s = nullptr;
                }
            }));
            
        ON_CALL(mockFFmpeg, av_malloc(_))
            .WillByDefault(Invoke([this](size_t size) {
                if (size > realRgbBuffer.size()) return (void*)nullptr;
                return (void*)realRgbBuffer.data();
            }));
            
        ON_CALL(mockFFmpeg, av_packet_alloc())
            .WillByDefault(Return(fakePacket));
            
        ON_CALL(mockFFmpeg, av_frame_alloc())
            .WillByDefault(Invoke([]() { return new AVFrame(); }));
            
        ON_CALL(mockFFmpeg, av_free(_))
            .WillByDefault(Return());
    }

    void TearDown() override {
        delete decoder;
        g_mockFFmpeg = nullptr;
        
        // Clean up fake structs
        if (fakeFmtCtx) delete fakeFmtCtx;
        if (fakeVideoStream) delete fakeVideoStream; 
        if (fakeAudioStream) delete fakeAudioStream;
        delete fakeCodec;
        delete fakeCodecCtx;
        if (fakeAudioCodecCtx) delete fakeAudioCodecCtx; 
        
        // These might have been freed by the code under test if it calls free functions
        // But since we mocked free functions to do nothing (except nulling in close_input), 
        // we should delete them here.
        delete fakeVideoFrame; // Note: av_frame_alloc in mock returns new AVFrame(), not fakeVideoFrame
        delete fakeFrameRGB;
        delete fakePacket;
    }
    
    // Helpers
    void CreateVideoStream() {
        fakeVideoStream = new AVStream();
        fakeVideoStream->codecpar = new AVCodecParameters();
        fakeVideoStream->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
        fakeVideoStream->codecpar->codec_id = AV_CODEC_ID_H264;
        fakeVideoStream->time_base = {1, 30};
        fakeVideoStream->avg_frame_rate = {30, 1};
        
        // Attach to context
        fakeFmtCtx->nb_streams = 1;
        fakeFmtCtx->streams = new AVStream*[1];
        fakeFmtCtx->streams[0] = fakeVideoStream;
    }

    void CreateAudioStream() {
        fakeAudioStream = new AVStream();
        fakeAudioStream->codecpar = new AVCodecParameters();
        fakeAudioStream->codecpar->codec_type = AVMEDIA_TYPE_AUDIO;
        fakeAudioStream->codecpar->codec_id = AV_CODEC_ID_MP3;
        fakeAudioStream->time_base = {1, 44100};
        
        if (fakeFmtCtx->nb_streams == 1) {
            // Realloc
            AVStream* vStream = fakeFmtCtx->streams[0];
            delete[] fakeFmtCtx->streams;
            fakeFmtCtx->streams = new AVStream*[2];
            fakeFmtCtx->streams[0] = vStream;
            fakeFmtCtx->streams[1] = fakeAudioStream;
            fakeFmtCtx->nb_streams = 2;
        } else {
             fakeFmtCtx->nb_streams = 1;
             fakeFmtCtx->streams = new AVStream*[1];
             fakeFmtCtx->streams[0] = fakeAudioStream;
        }
        
        fakeAudioCodecCtx = new AVCodecContext();
        fakeAudioCodecCtx->sample_rate = 44100;
        fakeAudioCodecCtx->ch_layout.nb_channels = 2;
        fakeAudioCodecCtx->sample_fmt = AV_SAMPLE_FMT_FLTP;
    }
    
    void MockOpenSuccess(bool withAudio = false) {
        EXPECT_CALL(mockFFmpeg, avformat_open_input(_, _, _, _))
            .WillOnce(DoAll(SetArgPointee<0>(fakeFmtCtx), Return(0)));
            
        EXPECT_CALL(mockFFmpeg, avformat_find_stream_info(_, _))
            .WillOnce(Return(0));
            
        CreateVideoStream();
        if (withAudio) {
            CreateAudioStream();
        }
        
        EXPECT_CALL(mockFFmpeg, avcodec_find_decoder(_))
            .WillRepeatedly(Return(fakeCodec)); 
            
        if (withAudio) {
            EXPECT_CALL(mockFFmpeg, avcodec_alloc_context3(_))
                .WillOnce(Return(fakeCodecCtx))       // Video context
                .WillOnce(Return(fakeAudioCodecCtx)); // Audio context
        } else {
             EXPECT_CALL(mockFFmpeg, avcodec_alloc_context3(_))
                .WillOnce(Return(fakeCodecCtx));
        }
            
        EXPECT_CALL(mockFFmpeg, avcodec_parameters_to_context(_, _))
            .WillRepeatedly(Return(0));
            
        EXPECT_CALL(mockFFmpeg, avcodec_open2(_, _, _))
            .WillRepeatedly(Return(0));
            
        if (withAudio) {
            EXPECT_CALL(mockFFmpeg, av_frame_alloc())
                .WillOnce(Return(fakeVideoFrame))
                .WillOnce(Return(fakeFrameRGB))
                .WillOnce(Return(new AVFrame())); // Audio frame
        } else {
            EXPECT_CALL(mockFFmpeg, av_frame_alloc())
                .WillOnce(Return(fakeVideoFrame))
                .WillOnce(Return(fakeFrameRGB));
        }
        
        EXPECT_CALL(mockFFmpeg, av_malloc(_)).WillRepeatedly(Invoke([this](size_t) { return (void*)realRgbBuffer.data(); }));
        EXPECT_CALL(mockFFmpeg, av_image_get_buffer_size(_,_,_,_)).WillRepeatedly(Return(1024));
        EXPECT_CALL(mockFFmpeg, av_image_fill_arrays(_,_,_,_,_,_,_)).WillRepeatedly(Return(1024));
        
        EXPECT_CALL(mockFFmpeg, sws_getContext(_,_,_,_,_,_,_,_,_,_))
            .WillOnce(Return(fakeSwsCtx));

        // Ensure swr_alloc returns valid pointer if withAudio
        if (withAudio) {
            EXPECT_CALL(mockFFmpeg, swr_alloc()).WillRepeatedly(Return((SwrContext*)0x999));
            EXPECT_CALL(mockFFmpeg, swr_init(_)).WillRepeatedly(Return(0));
            EXPECT_CALL(mockFFmpeg, swr_alloc_set_opts2(_,_,_,_,_,_,_,_,_)).WillRepeatedly(Return(0));
        }
        
        EXPECT_CALL(mockFFmpeg, av_packet_alloc())
            .WillOnce(Return(fakePacket));
    }
};

// ============================================================================
// TESTS
// ============================================================================

TEST_F(VideoDecoderTest, Construction_Destruction) {
    // Tests ctor/dtor implicit calls via SetUp/TearDown
}

TEST_F(VideoDecoderTest, Open_FailsUsingAvFormatOpen) {
    EXPECT_CALL(mockFFmpeg, avformat_open_input(_, _, _, _))
        .WillOnce(Return(-1));
    EXPECT_FALSE(decoder->open("test.mp4"));
}

TEST_F(VideoDecoderTest, Open_FailsStreamInfo) {
    EXPECT_CALL(mockFFmpeg, avformat_open_input(_, _, _, _))
        .WillOnce(DoAll(SetArgPointee<0>(fakeFmtCtx), Return(0)));
    EXPECT_CALL(mockFFmpeg, avformat_find_stream_info(_, _))
        .WillOnce(Return(-1));
    EXPECT_CALL(mockFFmpeg, avformat_close_input(_));
    
    EXPECT_FALSE(decoder->open("test.mp4"));
}

TEST_F(VideoDecoderTest, Open_FailsNoVideoStream) {
    EXPECT_CALL(mockFFmpeg, avformat_open_input(_, _, _, _))
        .WillOnce(DoAll(SetArgPointee<0>(fakeFmtCtx), Return(0)));
    EXPECT_CALL(mockFFmpeg, avformat_find_stream_info(_, _))
        .WillOnce(Return(0));
    
    // No streams created
    EXPECT_FALSE(decoder->open("test.mp4"));
}

TEST_F(VideoDecoderTest, Open_Success) {
    MockOpenSuccess(false);
    EXPECT_TRUE(decoder->open("test.mp4"));
    EXPECT_TRUE(decoder->isOpen());
    EXPECT_EQ(decoder->getWidth(), 640);
    EXPECT_EQ(decoder->getHeight(), 480);
}

TEST_F(VideoDecoderTest, GetNextFrame_VideoSuccess) {
    MockOpenSuccess(false);
    decoder->open("test.mp4");
    
    VideoFrame frame;
    
    // Simulate read frame - return video packet (stream 0)
    EXPECT_CALL(mockFFmpeg, av_read_frame(_, _))
        .WillOnce(Invoke([](AVFormatContext*, AVPacket* pkt) {
            pkt->stream_index = 0;
            return 0; // Success
        }));
        
    EXPECT_CALL(mockFFmpeg, avcodec_send_packet(_, _))
        .WillOnce(Return(0));
        
    EXPECT_CALL(mockFFmpeg, avcodec_receive_frame(_, _))
        .WillOnce(Invoke([this](AVCodecContext*, AVFrame* f) {
            // Populate frame
            f->width = 640;
            f->height = 480;
            return 0; // Success
        }));
    
    EXPECT_CALL(mockFFmpeg, sws_scale(_, _, _, _, _, _, _))
        .WillOnce(Return(480));
        
    EXPECT_CALL(mockFFmpeg, av_packet_unref(_));

    EXPECT_TRUE(decoder->getNextFrame(frame));
}

TEST_F(VideoDecoderTest, GetNextFrame_AudioSuccess) {
    MockOpenSuccess(true);
    // CreateAudioStream called inside MockOpenSuccess(true)
    
    // Since we call open() again, we need to re-expect some open calls or just manually set state
    // but easier to just MockOpenSuccess again but this time avcodec_find_decoder called twice
    // For simplicity, let's just use the existing open decoder and simulate audio frame from stream 1
    
    decoder->open("test.mp4");
    
    VideoFrame frame;
    
    // Simulate read frame - return AUDIO packet (stream 1)
    EXPECT_CALL(mockFFmpeg, av_read_frame(_, _))
        .WillOnce(Invoke([](AVFormatContext*, AVPacket* pkt) {
            pkt->stream_index = 1; // Audio
            return 0;
        }))
        // Then return VIDEO packet to exit loop in GetNextFrame (which waits for video or EOF)
        // Actually GetNextFrame loops until it gets a VIDEO frame OR EOF.
        // If it gets Audio, it queues it and continues loop.
        .WillOnce(Invoke([](AVFormatContext*, AVPacket* pkt) {
            pkt->stream_index = 0; // Video
            return 0;
        }));
        
    // Audio decoding calls - specific to audio context
    EXPECT_CALL(mockFFmpeg, avcodec_send_packet(fakeAudioCodecCtx, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(mockFFmpeg, avcodec_receive_frame(fakeAudioCodecCtx, _))
        .WillOnce(Return(0)) // First call gets frame
        .WillOnce(Return(-11)); // Second call returns EAGAIN to break loop
    
    // Swr setup calls (alloc, set_opts, init) happened in open()
    // Convert calls
    EXPECT_CALL(mockFFmpeg, swr_get_delay(_, _)).WillRepeatedly(Return(0));
    EXPECT_CALL(mockFFmpeg, av_rescale_rnd(_, _, _, _)).WillRepeatedly(Return(1024));
    EXPECT_CALL(mockFFmpeg, swr_convert(_, _, _, _, _)).WillRepeatedly(Return(1024)); // Samples out
        
    // Video decoding calls (for the second packet) - specific to video context
    EXPECT_CALL(mockFFmpeg, avcodec_send_packet(fakeCodecCtx, _)) // Expect video send packet
        .WillOnce(Return(0));
        
    EXPECT_CALL(mockFFmpeg, avcodec_receive_frame(fakeCodecCtx, _))
        .WillOnce(Return(0));
        
    EXPECT_CALL(mockFFmpeg, sws_scale(_, _, _, _, _, _, _))
        .WillOnce(Return(480));
        
    EXPECT_CALL(mockFFmpeg, av_packet_unref(_)).Times(2);

    EXPECT_TRUE(decoder->getNextFrame(frame));
    
    // Now check if audio is queued
    AudioFrame aFrame;
    EXPECT_TRUE(decoder->getNextAudioFrame(aFrame));
    EXPECT_EQ(aFrame.sampleRate, 44100);
}

TEST_F(VideoDecoderTest, Seek) {
    MockOpenSuccess(false);
    decoder->open("test.mp4");
    
    EXPECT_CALL(mockFFmpeg, av_seek_frame(_, _, _, _))
        .WillOnce(Return(0));
    EXPECT_CALL(mockFFmpeg, avcodec_flush_buffers(_)).Times(AtLeast(1));
    
    EXPECT_TRUE(decoder->seek(10.0));
}
