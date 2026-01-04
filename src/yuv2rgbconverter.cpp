#include "yuv2rgbconverter.h"
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QDebug>
#include "log.h"

//#define NEED_CREATE_CONTEXT
//#define NEED_FRAME_BUFF
#define OPENGL_MIRROR_Y //y坐标上下颠倒

extern bool g_enableGlReadPix;
// 顶点着色器代码
#ifdef OPENGL_MIRROR_Y
const char *vertexShaderSource =
    "attribute vec4 a_position;\n"
    "attribute vec2 a_texCoord;\n"
    "varying vec2 v_texCoord;\n"
    "void main() {\n"
    "    gl_Position = a_position;\n"
    "    v_texCoord = vec2(a_texCoord.x, 1.0-a_texCoord.y);\n"
    "}\n";
#else
const char *vertexShaderSource =
    "attribute vec4 a_position;\n"
    "attribute vec2 a_texCoord;\n"
    "varying vec2 v_texCoord;\n"
    "void main() {\n"
    "    gl_Position = a_position;\n"
    "    v_texCoord = a_texCoord;\n"
    "}\n";
#endif

// 片段着色器代码 - NV21到RGBA转换
const char *fragmentShaderSource =
    "precision mediump float;\n"
    "uniform sampler2D u_yTexture;\n"
    "uniform sampler2D u_uvTexture;\n"
    "varying vec2 v_texCoord;\n"
    "void main() {\n"
    "    // Sample YUV components\n"
    "    float y = texture2D(u_yTexture, v_texCoord).r;\n"
    "    vec2 uv = texture2D(u_uvTexture, v_texCoord).rg;\n"
    "    \n"
    "    // Convert UV range from [0,1] to [-0.5,0.5]\n"
    "    uv = uv * 2.0 - 1.0;\n"
    "    \n"
    "    // NV21 (YUV420SP) to RGB conversion\n"
    "    float r = y + 1.402 * uv.y;\n"
    "    float g = y - 0.344 * uv.x - 0.714 * uv.y;\n"
    "    float b = y + 1.772 * uv.x;\n"
    "    \n"
    "    // Ensure color values are within valid range [0,1]\n"
    "    r = clamp(r, 0.0, 1.0);\n"
    "    g = clamp(g, 0.0, 1.0);\n"
    "    b = clamp(b, 0.0, 1.0);\n"
    "    \n"
    "    // Output RGBA color\n"
    "    gl_FragColor = vec4(b, g, r, 1.0);\n"
    "}\n";

YUV2RGBConverter::YUV2RGBConverter(QObject *parent)
    : QObject(parent)
    , m_program(nullptr)
    , m_vertexBuffer(nullptr)
    , m_yTexture(0)
    , m_uvTexture(0)
    , m_framebuffer(0)
    , m_renderbuffer(0)
    , m_positionLoc(-1)
    , m_texCoordLoc(-1)
    , m_yTextureLoc(-1)
    , m_uvTextureLoc(-1)
    , m_initialized(false)
    , m_context(nullptr)
    , m_surface(nullptr)
{
    // 在构造函数中不初始化OpenGL，但可以预分配成员变量
}

YUV2RGBConverter::~YUV2RGBConverter()
{
    cleanup();
}

bool YUV2RGBConverter::initializeOpenGL()
{
    if (m_initialized) {
        return true;
    }

    //-------------------------------------------------------------------------------------------------------
#ifdef NEED_CREATE_CONTEXT
    // 创建OpenGL上下文（重用）
    m_context = new QOpenGLContext();
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGLES);
    format.setVersion(2, 0);
    m_context->setFormat(format);
    
    // 创建离屏表面（重用）
    m_surface = new QOffscreenSurface();
    m_surface->setFormat(format);
    m_surface->create();
    
    // 使上下文成为当前上下文
    if (!m_context->create() || !m_context->makeCurrent(m_surface)) {
        log_e("Failed to create OpenGL context");
        cleanup();
        return false;
    }
#endif
    //-------------------------------------------------------------------------------------------------------

    //OpenGL ES 3.2
    //const GLubyte* version = glGetString(GL_VERSION);
    //const GLubyte* glslVersion = glGetString(GL_SHADING_LANGUAGE_VERSION);
    //log_d("fastrvc---opengl version=%s, shading_version=%s.\n", version, glslVersion);
    
    // 初始化OpenGL函数
    if (!initializeOpenGLFunctions()) {
        log_e("Failed to initialize OpenGL ES 2.0 functions");
        cleanup();
        return false;
    }
    
    //-------------------------------------------------------------------------------------------------------------
    // 创建着色器程序
    m_program = new QOpenGLShaderProgram();
    // 添加并编译顶点着色器
    if (!m_program->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource)) {
        log_e("Vertex shader compilation failed: %s", qPrintable(m_program->log()));
        return false;
    }
    // 添加并编译片段着色器
    if (!m_program->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource)) {
        log_e("Fragment shader compilation failed: %s", qPrintable(m_program->log()));
        return false;
    }
    // 链接着色器程序
    if (!m_program->link()) {
        log_e("Shader program linking failed: %s", qPrintable(m_program->log()));
        return false;
    }
    // 绑定着色器程序
    m_program->bind();
    //-------------------------------------------------------------------------------------------------------------
    
    // 获取着色器变量位置
    m_positionLoc = m_program->attributeLocation("a_position");//顶点位置
    m_texCoordLoc = m_program->attributeLocation("a_texCoord");//纹理坐标

    m_yTextureLoc = m_program->uniformLocation("u_yTexture");//y纹理采样器
    m_uvTextureLoc = m_program->uniformLocation("u_uvTexture");//uv纹理采样器
    
    //------------------------------------------------------------------------------------------------------------
    // 创建顶点缓冲区
    m_vertexBuffer = new QOpenGLBuffer(QOpenGLBuffer::VertexBuffer);
    m_vertexBuffer->create();
    m_vertexBuffer->bind();
    
    // 定义全屏四边形的顶点和纹理坐标
    float vertices[] = {
        // 位置           纹理坐标
        -1.0f,  1.0f,    0.0f, 1.0f,
        -1.0f, -1.0f,    0.0f, 0.0f,
         1.0f, -1.0f,    1.0f, 0.0f,
         1.0f,  1.0f,    1.0f, 1.0f
    };
    
    // 分配顶点数据
    m_vertexBuffer->allocate(vertices, sizeof(vertices));
    //m_vertexBuffer->setUsagePattern(QOpenGLBuffer::StaticDraw);//设置为一次修改，多次使用(坐标不变,变得只是像素点)
    //------------------------------------------------------------------------------------------------------------
    
    // 设置顶点属性
    glVertexAttribPointer(m_positionLoc, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glVertexAttribPointer(m_texCoordLoc, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    
    glEnableVertexAttribArray(m_positionLoc);
    glEnableVertexAttribArray(m_texCoordLoc);
    
    // 创建纹理
    glGenTextures(1, &m_yTexture);
    glGenTextures(1, &m_uvTexture);
    
#ifdef NEED_FRAME_BUFF
    // 创建帧缓冲对象
    glGenFramebuffers(1, &m_framebuffer);
#endif

    log_d("fastrvc---glClearColor start.\n");
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    log_d("fastrvc---glClearColor end.\n");
    
    // 标记为已初始化
    m_initialized = true;
    
    return true;
}

bool YUV2RGBConverter::makeContextCurrent()
{
    #ifdef NEED_CREATE_CONTEXT
    if (!m_context || !m_surface) {
        return false;
    }
    
    // 确保上下文和表面有效
    if (!m_context->isValid() || !m_surface->isValid()) {
        return false;
    }
    
    // 使上下文成为当前上下文
    return m_context->makeCurrent(m_surface);
    #else
    return true;
    #endif
}

void YUV2RGBConverter::cleanup()
{
    if (!m_initialized) {
        return;
    }
    
    // 确保在有OpenGL上下文的情况下清理资源
    #ifdef NEED_CREATE_CONTEXT
    if (m_context && m_surface && m_context->isValid() && m_surface->isValid()) {
        // 尝试使上下文成为当前上下文
        if (m_context->makeCurrent(m_surface)) {
    #endif
            // 清理OpenGL资源
            if (m_yTexture) {
                glDeleteTextures(1, &m_yTexture);
                m_yTexture = 0;
            }
            if (m_uvTexture) {
                glDeleteTextures(1, &m_uvTexture);
                m_uvTexture = 0;
            }

            #ifdef NEED_FRAME_BUFF
            if (m_framebuffer) {
                glDeleteFramebuffers(1, &m_framebuffer);
                m_framebuffer = 0;
            }
            if (m_renderbuffer) {
                glDeleteRenderbuffers(1, &m_renderbuffer);
                m_renderbuffer = 0;
            }
            #endif

    #ifdef NEED_CREATE_CONTEXT
        }
    }
    #endif
    
    // 清理Qt对象
    delete m_vertexBuffer;
    m_vertexBuffer = nullptr;
    
    delete m_program;
    m_program = nullptr;
    
    #ifdef NEED_CREATE_CONTEXT
    // 清理上下文和表面
    delete m_context;
    m_context = nullptr;
    
    delete m_surface;
    m_surface = nullptr;
    #endif
    
    m_initialized = false;
}

int YUV2RGBConverter::convertNV21ToRGBA(unsigned char *nv21Data, int width, int height, int out_width, int out_height, unsigned char *pdata)
{
    if (!nv21Data) {
        log_e("Invalid input parameters， nv21Data=null.\n");
        return -1;
    }


    // 初始化OpenGL
    if (!initializeOpenGL()) {
        log_e("OpenGL initialization failed");
        return -2;
    }

    // 重用现有的OpenGL上下文
    if (!makeContextCurrent()) {
        log_e("Failed to set OpenGL context");
        return -3;
    }

    // 确保OpenGL函数已初始化
    if (!isInitialized()) {
        initializeOpenGLFunctions();
    }

    // 如果尺寸改变，重新配置纹理和帧缓冲
    if (m_currentSize != QSize(width, height)) {
        m_currentSize = QSize(width, height);

        // 设置Y纹理
        glBindTexture(GL_TEXTURE_2D, m_yTexture);//绑定纹理对象到纹理目标
        //在纹理映射过程中，GL_LUMINANCE 通常用于处理单通道数据，例如在渲染YUV 格式视频数据时，它对应于亮度分量（Y 数据）
        glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, width, height, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);//放大过滤，线性插值，平滑但计算量较大
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);//缩小过滤，线性插值，平滑但计算量较大
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);//S方向，当纹理坐标超出 [0, 1] 范围时，该模式会将坐标限制在纹理边缘的颜色上，即重复纹理边缘的像素颜色，从而避免拉伸或重复整个纹理图案
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);//T方向

        // 设置UV纹理（NV21格式中UV是交错的，我们将其视为RG纹理）
        glBindTexture(GL_TEXTURE_2D, m_uvTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RG, width / 2, height / 2, 0, GL_RG, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        #ifdef NEED_FRAME_BUFF
        // 配置帧缓冲
        glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);

        // 如果已经有渲染缓冲，删除它
        if (m_renderbuffer) {
            glDeleteRenderbuffers(1, &m_renderbuffer);
        }

        // 创建新的渲染缓冲
        glGenRenderbuffers(1, &m_renderbuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, m_renderbuffer);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, out_width, out_height);
        //glFramebufferRenderbuffer 用于将一个渲染缓冲对象（Renderbuffer Object）附加到当前绑定的帧缓冲对象（Framebuffer Object）的指定附件点上。‌
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, m_renderbuffer);

        // 检查帧缓冲状态
        // GL_FRAMEBUFFER_COMPLETE：帧缓冲完整，可安全用于渲染
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            qWarning("Framebuffer configuration failed");
            return -4;
        }
        #endif
    }

    // 更新纹理数据
    int ySize = width * height;
    int uvSize = width * height / 2;

    // 更新Y纹理
    glBindTexture(GL_TEXTURE_2D, m_yTexture);
    //该函数将 pixels 指向的数据复制到当前绑定纹理的指定子区域，替换原有像素。子区域由 (xoffset, yoffset) 起始，覆盖 width × height 的范围
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_LUMINANCE, GL_UNSIGNED_BYTE, nv21Data);

    // 更新UV纹理（NV21格式中UV数据从ySize开始）
    glBindTexture(GL_TEXTURE_2D, m_uvTexture);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width / 2, height / 2, GL_RG, GL_UNSIGNED_BYTE, nv21Data + ySize);

    #ifdef NEED_FRAME_BUFF
    // 绑定帧缓冲进行渲染
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
    #endif

    glViewport(0, 0, out_width, out_height);

    // 绑定着色器程序
    m_program->bind();

    // 设置纹理单元
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_yTexture);
    glUniform1i(m_yTextureLoc, 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_uvTexture);
    glUniform1i(m_uvTextureLoc, 1);

    // 绑定顶点缓冲区
    m_vertexBuffer->bind();

    // 启用顶点属性
    glEnableVertexAttribArray(m_positionLoc);
    glEnableVertexAttribArray(m_texCoordLoc);

    // 绘制四边形
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    // 读取渲染结果
    //        QImage rgbaImage(width, height, QImage::Format_ARGB32);

    if (g_enableGlReadPix) {
#ifdef NEED_CREATE_CONTEXT
        glReadPixels(0, 0, out_width, out_height, GL_RGBA, GL_UNSIGNED_BYTE, pdata);
#endif
    }

    // OpenGL坐标系原点在左下角，而QImage坐标系原点在左上角，需要翻转图像
    //    rgbaImage = rgbaImage.mirrored(false, true);

    #ifdef NEED_FRAME_BUFF
    // 切换回默认帧缓冲，渲染到屏幕
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    #endif

    // 解绑所有资源
    //在实际使用中，release方法通常与bind方法配对调用，以确保着色器程序的正确管理。例如，在绘制图形后，应调用release来释放程序绑定，避免影响其他绘制操作
    m_program->release();

    m_vertexBuffer->release();

#ifdef NEED_CREATE_CONTEXT
    // 确保解除当前上下文绑定
    if (m_context) {
        m_context->doneCurrent();
    }
#endif

    return 0;
}
