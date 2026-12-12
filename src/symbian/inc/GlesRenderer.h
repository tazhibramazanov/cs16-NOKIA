#ifndef CS16_GLES_RENDERER_H
#define CS16_GLES_RENDERER_H

/*
 * GlesRenderer.h -- optional OpenGL ES 1.1 / PowerVR MBX back end.
 *
 * libGLES_CM is loaded dynamically with RLibrary.  When the DLL is absent or
 * EGL/GLES initialization fails, IsReady() stays EFalse and the caller keeps
 * using the fast software CPU renderer.  No static DLL import is used, so a
 phone without a GPU never fails to start.
 *
 * GPU: BSP world geometry, brush models, model meshes and their textures.
 * CPU: game logic, physics, hitboxes, bots, audio, particles, HUD, and DSA blit.
 */
#include <e32std.h>
#include <GLES/gl.h>
#include "Assets.h"

class CRenderer;

typedef int TEglInt;
typedef int TEglDisplay;
typedef int TEglConfig;
typedef int TEglSurface;
typedef int TEglContext;

class CGlesRenderer
    {
public:
    CGlesRenderer();
    ~CGlesRenderer();

    /** Loads libGLES_CM, creates an EGL pbuffer context, resolves GLES calls.
     *  Never leaves on failure; just returns EFalse. */
    TBool Init(TInt aWidth, TInt aHeight);
    TBool IsReady() const { return iReady; }

    void SetMap(CMap* aMap);
    void BeginFrame(CRenderer& aRenderer);
    void RenderWorld(CRenderer& aRenderer);
    void RenderBrushModel(CRenderer& aRenderer, TInt aModel,
                          TReal32 aOffsetX, TReal32 aOffsetY, TReal32 aOffsetZ);
    void DrawMesh(CRenderer& aRenderer, const TModelMesh& aMesh,
                  const TReal32* aMatrix, TInt aBaseLevel, TBool aMirror, TBool aByNormals);

    /** Reads RGBA pbuffer into a RGB565 frame buffer (row 0 = top). */
    void Blit(TUint16* aDestination, TInt aWidth, TInt aHeight);

private:
    TBool LoadSymbols();
    TBool InitEgl(TInt aWidth, TInt aHeight);
    TBool EnsureTextures();
    void ReleaseTextures();
    GLuint MakeTexture(const TUint32* aPalette, const TUint8* aPixels,
                       TInt aWidth, TInt aHeight, TBool aMasked);
    void BindMapTexture(TInt aTexture);

private:
    RLibrary iLibrary;
    TBool iReady;
    TInt iWidth;
    TInt iHeight;
    CMap* iMap;
    CMap* iTexturedMap;

    GLuint* iMapTextures;
    TInt iMapTextureCount;
    GLuint* iModelTextures;
    TInt iModelTextureCount;

    TEglDisplay iDisplay;
    TEglConfig iConfig;
    TEglSurface iSurface;
    TEglContext iContext;

    /* EGL 1.1 (ordinals from libGLES_CM{000a0000}.lib). */
    TEglDisplay (*iEglGetDisplay)(TEglInt);
    TEglInt (*iEglInitialize)(TEglDisplay, TEglInt*, TEglInt*);
    TEglInt (*iEglChooseConfig)(TEglDisplay, const TEglInt*, TEglConfig*, TEglInt, TEglInt*);
    TEglSurface (*iEglCreatePbufferSurface)(TEglDisplay, TEglConfig, const TEglInt*);
    TEglContext (*iEglCreateContext)(TEglDisplay, TEglConfig, TEglContext, const TEglInt*);
    TEglInt (*iEglMakeCurrent)(TEglDisplay, TEglSurface, TEglSurface, TEglContext);
    TEglInt (*iEglDestroyContext)(TEglDisplay, TEglContext);
    TEglInt (*iEglDestroySurface)(TEglDisplay, TEglSurface);
    TEglInt (*iEglTerminate)(TEglDisplay);
    TEglInt (*iEglGetError)(TEglDisplay);

    /* GLES 1.1 core needed by the hybrid renderer. */
    void (*iGlViewport)(GLint, GLint, GLsizei, GLsizei);
    void (*iGlClearColor)(GLclampf, GLclampf, GLclampf, GLclampf);
    void (*iGlClearDepthf)(GLclampf);
    void (*iGlClear)(GLbitfield);
    void (*iGlEnable)(GLenum);
    void (*iGlDisable)(GLenum);
    void (*iGlDepthFunc)(GLenum);
    void (*iGlDepthMask)(GLboolean);
    void (*iGlBlendFunc)(GLenum, GLenum);
    void (*iGlAlphaFunc)(GLenum, GLclampf);
    void (*iGlShadeModel)(GLenum);
    void (*iGlMatrixMode)(GLenum);
    void (*iGlLoadIdentity)(void);
    void (*iGlLoadMatrixf)(const GLfloat*);
    void (*iGlFrustumf)(GLfloat, GLfloat, GLfloat, GLfloat, GLfloat, GLfloat);
    void (*iGlGenTextures)(GLsizei, GLuint*);
    void (*iGlDeleteTextures)(GLsizei, const GLuint*);
    void (*iGlBindTexture)(GLenum, GLuint);
    void (*iGlTexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
    void (*iGlTexParameteri)(GLenum, GLenum, GLint);
    void (*iGlTexParameterf)(GLenum, GLenum, GLfloat);
    void (*iGlTexEnvf)(GLenum, GLenum, GLfloat);
    void (*iGlEnableClientState)(GLenum);
    void (*iGlDisableClientState)(GLenum);
    void (*iGlVertexPointer)(GLint, GLenum, GLsizei, const void*);
    void (*iGlTexCoordPointer)(GLint, GLenum, GLsizei, const void*);
    void (*iGlColorPointer)(GLint, GLenum, GLsizei, const void*);
    void (*iGlNormalPointer)(GLenum, GLsizei, const void*);
    void (*iGlColor4ub)(GLubyte, GLubyte, GLubyte, GLubyte);
    void (*iGlDrawArrays)(GLenum, GLint, GLsizei);
    void (*iGlDrawElements)(GLenum, GLsizei, GLenum, const void*);
    void (*iGlReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*);
    GLenum (*iGlGetError)(void);
    void (*iGlFlush)(void);
    void (*iGlFinish)(void);
    TUint8* iReadBuffer;
    };

#endif // CS16_GLES_RENDERER_H
