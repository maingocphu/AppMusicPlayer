#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "service/multimedia/OpenGLVideoRenderer.h"
#include "mocks/OpenGLMock.h"
#include <vector>

using namespace Service;
using namespace testing;

// ============================================================================
// TEST FIXTURE
// ============================================================================

class OpenGLVideoRendererTest : public Test {
protected:
    NiceMock<MockOpenGL> mockGL;
    OpenGLVideoRenderer* renderer;

    void SetUp() override {
        g_mockOpenGL = &mockGL;
        renderer = new OpenGLVideoRenderer();
    }

    void TearDown() override {
        delete renderer;
        g_mockOpenGL = nullptr;
    }
};

// ============================================================================
// TESTS
// ============================================================================

TEST_F(OpenGLVideoRendererTest, InitialState) {
    EXPECT_EQ(renderer->getTextureId(), 0);
}

TEST_F(OpenGLVideoRendererTest, UpdateTexture_EmptyData_DoesNothing) {
    EXPECT_CALL(mockGL, glGenTextures(_, _)).Times(0);
    std::vector<uint8_t> emptyData;
    renderer->updateTexture(100, 100, emptyData);
    EXPECT_EQ(renderer->getTextureId(), 0);
}

TEST_F(OpenGLVideoRendererTest, UpdateTexture_CreatesNewTexture) {
    int width = 640;
    int height = 480;
    std::vector<uint8_t> data(width * height * 3, 0);

    // Expectation: Generate Texture -> Bind -> Parameters -> Allocate
    EXPECT_CALL(mockGL, glGenTextures(1, _))
        .WillOnce(Invoke([](GLsizei n, GLuint* textures) {
            *textures = 123; // Retrieve simulated ID
        }));
    
    EXPECT_CALL(mockGL, glBindTexture(GL_TEXTURE_2D, 123)).Times(AtLeast(1));
    EXPECT_CALL(mockGL, glTexParameteri(_, _, _)).Times(4); // 4 params set
    EXPECT_CALL(mockGL, glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr));
    
    // Then upload data
    EXPECT_CALL(mockGL, glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, _));

    renderer->updateTexture(width, height, data);
    EXPECT_EQ(renderer->getTextureId(), 123);
}

TEST_F(OpenGLVideoRendererTest, UpdateTexture_UpdatesExisting_IfSizeMatches) {
    int width = 640;
    int height = 480;
    std::vector<uint8_t> data(width * height * 3, 0);

    // Setup initial state
    EXPECT_CALL(mockGL, glGenTextures(1, _))
        .WillOnce(Invoke([](GLsizei n, GLuint* textures) { *textures = 123; }));
    renderer->updateTexture(width, height, data);
    Mock::VerifyAndClearExpectations(&mockGL);

    // Second call with same size
    EXPECT_CALL(mockGL, glGenTextures(_, _)).Times(0);
    EXPECT_CALL(mockGL, glBindTexture(GL_TEXTURE_2D, 123));
    EXPECT_CALL(mockGL, glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, _));

    renderer->updateTexture(width, height, data);
    EXPECT_EQ(renderer->getTextureId(), 123);
}

TEST_F(OpenGLVideoRendererTest, UpdateTexture_Recreates_IfSizeChanges) {
    int width1 = 100, height1 = 100;
    std::vector<uint8_t> data1(width1 * height1 * 3, 0);
    
    // First texture
    EXPECT_CALL(mockGL, glGenTextures(1, _))
        .WillOnce(Invoke([](GLsizei, GLuint* textures) { *textures = 10; }));
    renderer->updateTexture(width1, height1, data1);
    Mock::VerifyAndClearExpectations(&mockGL);
    
    // Resize
    int width2 = 200, height2 = 200;
    std::vector<uint8_t> data2(width2 * height2 * 3, 0);
    
    // Verify sequence: Delete old (10) -> Create new (20)
    {
        InSequence s;
        EXPECT_CALL(mockGL, glDeleteTextures(1, Pointee(10)));
        EXPECT_CALL(mockGL, glGenTextures(1, _))
            .WillOnce(Invoke([](GLsizei, GLuint* textures) { *textures = 20; }));
        EXPECT_CALL(mockGL, glBindTexture(GL_TEXTURE_2D, 20)); // createTexture -> bind
        EXPECT_CALL(mockGL, glTexParameteri(_, _, _)).Times(4);
        EXPECT_CALL(mockGL, glTexImage2D(_, _, _, width2, height2, _, _, _, _));
        
        EXPECT_CALL(mockGL, glBindTexture(GL_TEXTURE_2D, 20)); // updateTexture -> bind
        EXPECT_CALL(mockGL, glTexSubImage2D(_, _, _, _, width2, height2, _, _, _));
    }

    renderer->updateTexture(width2, height2, data2);
    Mock::VerifyAndClearExpectations(&mockGL);

    // Verify destructor logic
    EXPECT_CALL(mockGL, glDeleteTextures(1, Pointee(20)));
    delete renderer;
    renderer = nullptr; 
}

TEST_F(OpenGLVideoRendererTest, Clear_DeletesTexture) {
    int width = 100, height = 100;
    std::vector<uint8_t> data(width * height * 3, 0);
    
    EXPECT_CALL(mockGL, glGenTextures(1, _))
        .WillOnce(Invoke([](GLsizei n, GLuint* textures) { *textures = 55; }));
    renderer->updateTexture(width, height, data);
    
    EXPECT_CALL(mockGL, glDeleteTextures(1, Pointee(55)));
    renderer->clear();
    
    EXPECT_EQ(renderer->getTextureId(), 0);
}

TEST_F(OpenGLVideoRendererTest, Clear_DoesNothingIfNoTexture) {
    EXPECT_CALL(mockGL, glDeleteTextures(_, _)).Times(0);
    renderer->clear();
}

TEST_F(OpenGLVideoRendererTest, Destructor_ClearsTexture) {
    // We need to manually control lifecycle to test destructor
    MockOpenGL localMock;
    g_mockOpenGL = &localMock;
    
    OpenGLVideoRenderer* localRenderer = new OpenGLVideoRenderer();
    
    // Create texture
    EXPECT_CALL(localMock, glGenTextures(1, _))
        .WillOnce(Invoke([](GLsizei n, GLuint* textures) { *textures = 99; }));
    std::vector<uint8_t> data(100, 0);
    localRenderer->updateTexture(10, 10, data);
    
    // Destructor should call DeleteTextures
    EXPECT_CALL(localMock, glDeleteTextures(1, Pointee(99)));
    delete localRenderer;
    
    g_mockOpenGL = nullptr;
}
