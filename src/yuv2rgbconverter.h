#ifndef YUV2RGBCONVERTER_H
#define YUV2RGBCONVERTER_H

#include <QObject>
#include <QOpenGLWidget>
#include <QOpenGLFunctions_ES2>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLTexture>
#include <QOffscreenSurface>
#include <QImage>

class YUV2RGBConverter : public QObject, protected QOpenGLFunctions_ES2
{
    Q_OBJECT

public:
    explicit YUV2RGBConverter(QObject *parent = nullptr);
    ~YUV2RGBConverter();
    
public:
    bool initializeOpenGL();
    int convertNV21ToRGBA(unsigned char *nv21Data, int width, int height, int out_width, int out_height, unsigned char *pdata);
    void cleanup();
private:
    bool makeContextCurrent();
    
private:
    QOpenGLShaderProgram *m_program;     // 着色器程序
    QOpenGLBuffer *m_vertexBuffer;       // 顶点缓冲区
    GLuint m_yTexture;                   // Y分量纹理
    GLuint m_uvTexture;                  // UV分量纹理
    QSize m_currentSize;                 // 当前图像尺寸
    bool m_initialized;                  // 是否已初始化
    // OpenGL相关ID
    GLuint m_framebuffer;                // 帧缓冲对象
    GLuint m_renderbuffer;               // 渲染缓冲对象
    
    // 着色器位置
    int m_positionLoc;                   // 顶点位置
    int m_texCoordLoc;                   // 纹理坐标
    int m_yTextureLoc;                   // Y纹理采样器
    int m_uvTextureLoc;                  // UV纹理采样器
    
    // 重用的OpenGL上下文和表面
    QOpenGLContext *m_context;           // 重用的OpenGL上下文
    QOffscreenSurface *m_surface;        // 重用的离屏表面
};

#endif // YUV2RGBCONVERTER_H
