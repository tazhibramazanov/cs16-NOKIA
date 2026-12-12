/*
 * GlesRenderer.cpp -- hybrid GPU/CPU rendering for S60 3rd FP1/MR (PowerVR MBX).
 *
 * The DLL is loaded with RLibrary and every GLES call is reached through an
 * ordinal-resolved function pointer.  There is no static libgles_cm import:
 * a phone without libGLES_CM.dll starts normally and uses the CPU renderer.
 */
#include "GlesRenderer.h"
#include "Renderer.h"
#include <e32std.h>

/* EGL 1.1 constants (Symbian egltypes.h uses 32-bit integer handles). */
namespace
    {
    const TEglInt KEglNone = 0x3038;
    const TEglInt KEglSuccess = 0x3000;
    const TEglInt KEglSurfaceType = 0x3033;
    const TEglInt KEglPbufferBit = 0x01;
    const TEglInt KEglRedSize = 0x3024;
    const TEglInt KEglGreenSize = 0x3022;
    const TEglInt KEglBlueSize = 0x3023;
    const TEglInt KEglAlphaSize = 0x3021;
    const TEglInt KEglDepthSize = 0x3025;
    const TEglInt KEglWidth = 0x3057;
    const TEglInt KEglHeight = 0x3056;
    const TInt KMaxGlesFaceVerts = 60;
    const TInt KMaxGlesMeshVerts = 512;
    const TInt KMaxGlesMeshTriangles = 4096;

    inline TReal32 GlesMax(TReal32 aA, TReal32 aB) { return aA > aB ? aA : aB; }

    inline TInt GlesClampInt(TInt aValue, TInt aLow, TInt aHigh)
        { return aValue < aLow ? aLow : (aValue > aHigh ? aHigh : aValue); }
    }

CGlesRenderer::CGlesRenderer()
    : iReady(EFalse), iWidth(0), iHeight(0), iMap(NULL), iTexturedMap(NULL),
      iMapTextures(NULL), iMapTextureCount(0), iModelTextures(NULL), iModelTextureCount(0),
      iDisplay(0), iConfig(0), iSurface(0), iContext(0),
      iEglGetDisplay(NULL), iEglInitialize(NULL), iEglChooseConfig(NULL),
      iEglCreatePbufferSurface(NULL), iEglCreateContext(NULL), iEglMakeCurrent(NULL),
      iEglDestroyContext(NULL), iEglDestroySurface(NULL), iEglTerminate(NULL), iEglGetError(NULL),
      iGlViewport(NULL), iGlClearColor(NULL), iGlClearDepthf(NULL), iGlClear(NULL),
      iGlEnable(NULL), iGlDisable(NULL), iGlDepthFunc(NULL), iGlDepthMask(NULL),
      iGlBlendFunc(NULL), iGlAlphaFunc(NULL), iGlShadeModel(NULL),
      iGlMatrixMode(NULL), iGlLoadIdentity(NULL), iGlLoadMatrixf(NULL), iGlFrustumf(NULL),
      iGlGenTextures(NULL), iGlDeleteTextures(NULL), iGlBindTexture(NULL),
      iGlTexImage2D(NULL), iGlTexParameteri(NULL), iGlTexParameterf(NULL), iGlTexEnvf(NULL),
      iGlEnableClientState(NULL), iGlDisableClientState(NULL), iGlVertexPointer(NULL),
      iGlTexCoordPointer(NULL), iGlColorPointer(NULL), iGlNormalPointer(NULL),
      iGlColor4ub(NULL), iGlDrawArrays(NULL), iGlDrawElements(NULL),
      iGlReadPixels(NULL), iGlGetError(NULL), iGlFlush(NULL), iGlFinish(NULL),
      iReadBuffer(NULL)
    {
    }

CGlesRenderer::~CGlesRenderer()
    {
    ReleaseTextures();
    delete[] iReadBuffer;
    iReadBuffer = NULL;
    if (iReady)
        {
        if (iEglMakeCurrent) iEglMakeCurrent(iDisplay, 0, 0, 0);
        if (iEglDestroyContext && iContext) iEglDestroyContext(iDisplay, iContext);
        if (iEglDestroySurface && iSurface) iEglDestroySurface(iDisplay, iSurface);
        if (iEglTerminate && iDisplay) iEglTerminate(iDisplay);
        }
    iLibrary.Close();
    }

TBool CGlesRenderer::Init(TInt aWidth, TInt aHeight)
    {
    iWidth = aWidth > 0 ? aWidth : 240;
    iHeight = aHeight > 0 ? aHeight : 320;
    TInt err = iLibrary.Load(_L("libGLES_CM"));
    if (err != KErrNone) err = iLibrary.Load(_L("libgles_cm"));
    if (err != KErrNone) return EFalse;   /* no GPU DLL: CPU renderer stays active */

    if (!LoadSymbols() || !InitEgl(iWidth, iHeight))
        {
        iLibrary.Close();
        return EFalse;
        }
    iReadBuffer = new TUint8[iWidth * iHeight * 4];
    if (!iReadBuffer)
        {
        iLibrary.Close();
        return EFalse;
        }
    iReady = ETrue;
    return ETrue;
    }

template <class T> static T GlesFn(TLibraryFunction aFunction)
    { return (T)aFunction; }

TBool CGlesRenderer::LoadSymbols()
    {
    iEglGetDisplay = GlesFn<TEglDisplay (*)(TEglInt)>(iLibrary.Lookup(14));
    iEglInitialize = GlesFn<TEglInt (*)(TEglDisplay, TEglInt*, TEglInt*)>(iLibrary.Lookup(17));
    iEglChooseConfig = GlesFn<TEglInt (*)(TEglDisplay, const TEglInt*, TEglConfig*, TEglInt, TEglInt*)>(iLibrary.Lookup(1));
    iEglCreatePbufferSurface = GlesFn<TEglSurface (*)(TEglDisplay, TEglConfig, const TEglInt*)>(iLibrary.Lookup(4));
    iEglCreateContext = GlesFn<TEglContext (*)(TEglDisplay, TEglConfig, TEglContext, const TEglInt*)>(iLibrary.Lookup(3));
    iEglMakeCurrent = GlesFn<TEglInt (*)(TEglDisplay, TEglSurface, TEglSurface, TEglContext)>(iLibrary.Lookup(18));
    iEglDestroyContext = GlesFn<TEglInt (*)(TEglDisplay, TEglContext)>(iLibrary.Lookup(7));
    iEglDestroySurface = GlesFn<TEglInt (*)(TEglDisplay, TEglSurface)>(iLibrary.Lookup(8));
    iEglTerminate = GlesFn<TEglInt (*)(TEglDisplay)>(iLibrary.Lookup(23));
    iEglGetError = GlesFn<TEglInt (*)(TEglDisplay)>(iLibrary.Lookup(15));

    iGlViewport = GlesFn<void (*)(GLint, GLint, GLsizei, GLsizei)>(iLibrary.Lookup(132));
    iGlClearColor = GlesFn<void (*)(GLclampf, GLclampf, GLclampf, GLclampf)>(iLibrary.Lookup(32));
    iGlClearDepthf = GlesFn<void (*)(GLclampf)>(iLibrary.Lookup(34));
    iGlClear = GlesFn<void (*)(GLbitfield)>(iLibrary.Lookup(31));
    iGlEnable = GlesFn<void (*)(GLenum)>(iLibrary.Lookup(56));
    iGlDisable = GlesFn<void (*)(GLenum)>(iLibrary.Lookup(52));
    iGlDepthFunc = GlesFn<void (*)(GLenum)>(iLibrary.Lookup(48));
    iGlDepthMask = GlesFn<void (*)(GLboolean)>(iLibrary.Lookup(49));
    iGlBlendFunc = GlesFn<void (*)(GLenum, GLenum)>(iLibrary.Lookup(30));
    iGlAlphaFunc = GlesFn<void (*)(GLenum, GLclampf)>(iLibrary.Lookup(27));
    iGlShadeModel = GlesFn<void (*)(GLenum)>(iLibrary.Lookup(116));
    iGlMatrixMode = GlesFn<void (*)(GLenum)>(iLibrary.Lookup(90));
    iGlLoadIdentity = GlesFn<void (*)(void)>(iLibrary.Lookup(82));
    iGlLoadMatrixf = GlesFn<void (*)(const GLfloat*)>(iLibrary.Lookup(83));
    iGlFrustumf = GlesFn<void (*)(GLfloat, GLfloat, GLfloat, GLfloat, GLfloat, GLfloat)>(iLibrary.Lookup(65));
    iGlGenTextures = GlesFn<void (*)(GLsizei, GLuint*)>(iLibrary.Lookup(67));
    iGlDeleteTextures = GlesFn<void (*)(GLsizei, const GLuint*)>(iLibrary.Lookup(47));
    iGlBindTexture = GlesFn<void (*)(GLenum, GLuint)>(iLibrary.Lookup(29));
    iGlTexImage2D = GlesFn<void (*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)>(iLibrary.Lookup(125));
    iGlTexParameteri = GlesFn<void (*)(GLenum, GLenum, GLint)>(iLibrary.Lookup(170));
    iGlTexParameterf = GlesFn<void (*)(GLenum, GLenum, GLfloat)>(iLibrary.Lookup(126));
    iGlTexEnvf = GlesFn<void (*)(GLenum, GLenum, GLfloat)>(iLibrary.Lookup(121));
    iGlEnableClientState = GlesFn<void (*)(GLenum)>(iLibrary.Lookup(57));
    iGlDisableClientState = GlesFn<void (*)(GLenum)>(iLibrary.Lookup(53));
    iGlVertexPointer = GlesFn<void (*)(GLint, GLenum, GLsizei, const void*)>(iLibrary.Lookup(131));
    iGlTexCoordPointer = GlesFn<void (*)(GLint, GLenum, GLsizei, const void*)>(iLibrary.Lookup(120));
    iGlColorPointer = GlesFn<void (*)(GLint, GLenum, GLsizei, const void*)>(iLibrary.Lookup(41));
    iGlNormalPointer = GlesFn<void (*)(GLenum, GLsizei, const void*)>(iLibrary.Lookup(97));
    iGlColor4ub = GlesFn<void (*)(GLubyte, GLubyte, GLubyte, GLubyte)>(iLibrary.Lookup(139));
    iGlDrawArrays = GlesFn<void (*)(GLenum, GLint, GLsizei)>(iLibrary.Lookup(54));
    iGlDrawElements = GlesFn<void (*)(GLenum, GLsizei, GLenum, const void*)>(iLibrary.Lookup(55));
    iGlReadPixels = GlesFn<void (*)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*)>(iLibrary.Lookup(108));
    iGlGetError = GlesFn<GLenum (*)(void)>(iLibrary.Lookup(68));
    iGlFlush = GlesFn<void (*)(void)>(iLibrary.Lookup(59));
    iGlFinish = GlesFn<void (*)(void)>(iLibrary.Lookup(58));

    return iEglGetDisplay && iEglInitialize && iEglChooseConfig && iEglCreatePbufferSurface &&
           iEglCreateContext && iEglMakeCurrent && iEglDestroyContext && iEglDestroySurface &&
           iEglTerminate && iEglGetError && iGlViewport && iGlClearColor && iGlClearDepthf && iGlClear &&
           iGlEnable && iGlDisable && iGlDepthFunc && iGlDepthMask && iGlBlendFunc &&
           iGlAlphaFunc && iGlShadeModel && iGlMatrixMode && iGlLoadIdentity &&
           iGlLoadMatrixf && iGlFrustumf && iGlGenTextures && iGlDeleteTextures &&
           iGlBindTexture && iGlTexImage2D && iGlTexParameteri && iGlTexParameterf &&
           iGlTexEnvf && iGlEnableClientState && iGlDisableClientState &&
           iGlVertexPointer && iGlTexCoordPointer && iGlColorPointer && iGlNormalPointer &&
           iGlColor4ub && iGlDrawArrays && iGlDrawElements && iGlReadPixels &&
           iGlGetError && iGlFlush && iGlFinish;
    }

TBool CGlesRenderer::InitEgl(TInt aWidth, TInt aHeight)
    {
    if (!iEglGetDisplay || !iEglInitialize || !iEglChooseConfig ||
        !iEglCreatePbufferSurface || !iEglCreateContext || !iEglMakeCurrent)
        return EFalse;
    iDisplay = iEglGetDisplay(0);
    if (!iDisplay) return EFalse;
    TEglInt major = 0, minor = 0;
    if (!iEglInitialize(iDisplay, &major, &minor)) return EFalse;

    const TEglInt attributes[] = {
        KEglSurfaceType, KEglPbufferBit,
        KEglRedSize, 5, KEglGreenSize, 6, KEglBlueSize, 5, KEglAlphaSize, 8,
        KEglDepthSize, 16,
        KEglNone
        };
    TEglInt count = 0;
    if (!iEglChooseConfig(iDisplay, attributes, &iConfig, 1, &count) || count <= 0)
        return EFalse;

    const TEglInt surfaceAttributes[] = { KEglWidth, aWidth, KEglHeight, aHeight, KEglNone };
    iSurface = iEglCreatePbufferSurface(iDisplay, iConfig, surfaceAttributes);
    if (!iSurface) return EFalse;
    iContext = iEglCreateContext(iDisplay, iConfig, 0, NULL);
    if (!iContext) return EFalse;
    if (!iEglMakeCurrent(iDisplay, iSurface, iSurface, iContext)) return EFalse;
    return iEglGetError(iDisplay) == KEglSuccess;
    }

GLuint CGlesRenderer::MakeTexture(const TUint32* aPalette, const TUint8* aPixels,
                                  TInt aWidth, TInt aHeight, TBool aMasked)
    {
    GLuint id = 0;
    if (!aPixels || aWidth <= 0 || aHeight <= 0 || aWidth > 1024 || aHeight > 1024)
        return 0;
    iGlGenTextures(1, &id);
    if (!id) return 0;
    iGlBindTexture(GL_TEXTURE_2D, id);
    iGlTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    iGlTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    iGlTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    iGlTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    iGlTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);

    const TInt pixels = aWidth * aHeight;
    TUint8* rgba = new TUint8[pixels * 4];
    if (!rgba)
        {
        iGlDeleteTextures(1, &id);
        return 0;
        }
    for (TInt i = 0; i < pixels; i++)
        {
        const TInt index = aPixels[i] & 255;
        const TUint32 color = aPalette ? aPalette[index] : 0xFFFFFFFFu;
        rgba[i * 4] = (TUint8)((color >> 16) & 255);
        rgba[i * 4 + 1] = (TUint8)((color >> 8) & 255);
        rgba[i * 4 + 2] = (TUint8)(color & 255);
        rgba[i * 4 + 3] = (aMasked && index == 255) ? 0 : 255;
        }
    iGlTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, aWidth, aHeight, 0,
                  GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    delete[] rgba;
    return id;
    }

void CGlesRenderer::ReleaseTextures()
    {
    if (!iReady || !iGlDeleteTextures) return;
    if (iMapTextures && iMapTextureCount)
        iGlDeleteTextures(iMapTextureCount, iMapTextures);
    if (iModelTextures && iModelTextureCount)
        iGlDeleteTextures(iModelTextureCount, iModelTextures);
    delete[] iMapTextures;
    iMapTextures = NULL;
    iMapTextureCount = 0;
    delete[] iModelTextures;
    iModelTextures = NULL;
    iModelTextureCount = 0;
    iTexturedMap = NULL;
    }

TBool CGlesRenderer::EnsureTextures()
    {
    if (!iReady || !iMap) return EFalse;
    if (iTexturedMap == iMap && iMapTextures && iModelTextures) return ETrue;
    ReleaseTextures();
    iMapTextureCount = iMap->numTex;
    if (iMapTextureCount <= 0) return EFalse;
    iMapTextures = new GLuint[iMapTextureCount];
    if (!iMapTextures) { iMapTextureCount = 0; return EFalse; }
    for (TInt i = 0; i < iMapTextureCount; i++) iMapTextures[i] = 0;
    for (TInt t = 0; t < iMapTextureCount; t++)
        {
        const TBool masked = (iMap->texFlags[t] & 2) != 0;
        iMapTextures[t] = MakeTexture(iMap->pal, iMap->texMip[t * 3],
                                      iMap->texW[t], iMap->texH[t], masked);
        }
    iModelTextureCount = CModel::iModelTextureCount;
    if (iModelTextureCount > KModelTextures) iModelTextureCount = KModelTextures;
    if (iModelTextureCount > 0)
        {
        iModelTextures = new GLuint[iModelTextureCount];
        if (iModelTextures)
            {
            for (TInt i = 0; i < iModelTextureCount; i++) iModelTextures[i] = 0;
            for (TInt i = 0; i < iModelTextureCount; i++)
                iModelTextures[i] = MakeTexture(CModel::iModelPalette,
                    CModel::iModelTexture[i], CModel::iModelTextureWidth[i],
                    CModel::iModelTextureHeight[i], EFalse);
            }
        else iModelTextureCount = 0;
        }
    iTexturedMap = iMap;
    return ETrue;
    }

void CGlesRenderer::SetMap(CMap* aMap)
    {
    if (iMap != aMap)
        {
        iMap = aMap;
        iTexturedMap = NULL;
        }
    }

void CGlesRenderer::BindMapTexture(TInt aTexture)
    {
    if (aTexture < 0 || aTexture >= iMapTextureCount || !iMapTextures[aTexture])
        iGlBindTexture(GL_TEXTURE_2D, 0);
    else
        iGlBindTexture(GL_TEXTURE_2D, iMapTextures[aTexture]);
    }

void CGlesRenderer::BeginFrame(CRenderer& aRenderer)
    {
    if (!iReady || !EnsureTextures()) return;
    iGlViewport(0, 0, iWidth, iHeight);
    iGlClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    iGlClearDepthf(1.0f);
    iGlClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    iGlEnable(GL_DEPTH_TEST);
    iGlDepthFunc(GL_LEQUAL);
    iGlDepthMask(GL_TRUE);
    iGlEnable(GL_TEXTURE_2D);
    iGlEnableClientState(GL_VERTEX_ARRAY);
    iGlEnableClientState(GL_TEXTURE_COORD_ARRAY);
    iGlTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    iGlShadeModel(GL_SMOOTH);

    const GLfloat nearPlane = 1.0f;
    const GLfloat farPlane = aRenderer.iDrawDistance > 0.0f ? aRenderer.iDrawDistance : 1600.0f;
    const GLfloat left = -nearPlane * aRenderer.iCenterX / aRenderer.iXScale;
    const GLfloat right = nearPlane * (aRenderer.iWidth - aRenderer.iCenterX) / aRenderer.iXScale;
    const GLfloat bottom = -nearPlane * aRenderer.iCenterY / aRenderer.iYScale;
    const GLfloat top = nearPlane * (aRenderer.iHeight - aRenderer.iCenterY) / aRenderer.iYScale;
    iGlMatrixMode(GL_PROJECTION);
    iGlLoadIdentity();
    iGlFrustumf(left, right, bottom, top, nearPlane, farPlane);

    /* World -> OpenGL camera matrix.  GLES looks down -Z; our forward is +Z. */
    const TReal32 ex = aRenderer.iEyeX, ey = aRenderer.iEyeY, ez = aRenderer.iEyeZ;
    const GLfloat m[16] = {
        (GLfloat)aRenderer.iRightX, (GLfloat)aRenderer.iUpX, (GLfloat)-aRenderer.iForwardX, 0.0f,
        (GLfloat)aRenderer.iRightY, (GLfloat)aRenderer.iUpY, (GLfloat)-aRenderer.iForwardY, 0.0f,
        (GLfloat)aRenderer.iRightZ, (GLfloat)aRenderer.iUpZ, (GLfloat)-aRenderer.iForwardZ, 0.0f,
        (GLfloat)-(aRenderer.iRightX * ex + aRenderer.iRightY * ey + aRenderer.iRightZ * ez),
        (GLfloat)-(aRenderer.iUpX * ex + aRenderer.iUpY * ey + aRenderer.iUpZ * ez),
        (GLfloat)(aRenderer.iForwardX * ex + aRenderer.iForwardY * ey + aRenderer.iForwardZ * ez),
        1.0f
        };
    iGlMatrixMode(GL_MODELVIEW);
    iGlLoadMatrixf(m);
    iGlColor4ub(255, 255, 255, 255);
    }

void CGlesRenderer::RenderWorld(CRenderer& aRenderer)
    {
    if (!iReady || !iMap || !EnsureTextures()) return;
    GLfloat positions[KMaxGlesFaceVerts * 3];
    GLfloat coordinates[KMaxGlesFaceVerts * 2];
    TInt boundTexture = -1;
    for (TInt face = 0; face < iMap->numFaces; face++)
        {
        const TInt tex = iMap->fTex[face];
        if (tex < 0 || tex >= iMapTextureCount) continue;
        if ((iMap->texFlags[tex] & 6) != 0) continue;   /* alpha faces stay on CPU */
        const TInt count = iMap->fNumV[face];
        if (count < 3 || count > KMaxGlesFaceVerts) continue;
        const TInt plane = iMap->fPlane[face] & 0xFFFF;
        const TReal32 distance = iMap->plNx[plane] * aRenderer.iEyeX +
                                 iMap->plNy[plane] * aRenderer.iEyeY +
                                 iMap->plNz[plane] * aRenderer.iEyeZ - iMap->plD[plane];
        if ((distance >= 0) != (iMap->fSide[face] == 0)) continue;

        const TInt first = iMap->fFirstV[face];
        const TInt offset = face * 4;
        for (TInt i = 0; i < count; i++)
            {
            const TInt vertex = iMap->fvert[first + i] & 0xFFFF;
            const TReal32 x = iMap->vx[vertex], y = iMap->vy[vertex], z = iMap->vz[vertex];
            positions[i * 3] = (GLfloat)x;
            positions[i * 3 + 1] = (GLfloat)y;
            positions[i * 3 + 2] = (GLfloat)z;
            coordinates[i * 2] = (GLfloat)((iMap->fS[offset] * x + iMap->fS[offset + 1] * y +
                                             iMap->fS[offset + 2] * z + iMap->fS[offset + 3]) /
                                            GlesMax(1.0f, (TReal32)iMap->texW[tex]));
            coordinates[i * 2 + 1] = (GLfloat)((iMap->fT[offset] * x + iMap->fT[offset + 1] * y +
                                                 iMap->fT[offset + 2] * z + iMap->fT[offset + 3]) /
                                                GlesMax(1.0f, (TReal32)iMap->texH[tex]));
            }
        if (boundTexture != tex) { BindMapTexture(tex); boundTexture = tex; }
        iGlVertexPointer(3, GL_FLOAT, 0, positions);
        iGlTexCoordPointer(2, GL_FLOAT, 0, coordinates);
        iGlDrawArrays(GL_TRIANGLE_FAN, 0, count);
        }
    }

void CGlesRenderer::RenderBrushModel(CRenderer& aRenderer, TInt aModel,
                                     TReal32 aOffsetX, TReal32 aOffsetY, TReal32 aOffsetZ)
    {
    if (!iReady || !iMap || !EnsureTextures() || aModel < 0 || aModel >= iMap->numModels) return;
    GLfloat positions[KMaxGlesFaceVerts * 3];
    GLfloat coordinates[KMaxGlesFaceVerts * 2];
    TInt boundTexture = -1;
    const TInt firstFace = iMap->mFirstFace[aModel];
    const TInt faceCount = iMap->mNumFaces[aModel];
    for (TInt face = firstFace; face < firstFace + faceCount; face++)
        {
        const TInt tex = iMap->fTex[face];
        if (tex < 0 || tex >= iMapTextureCount) continue;
        const TInt count = iMap->fNumV[face];
        if (count < 3 || count > KMaxGlesFaceVerts) continue;
        const TInt plane = iMap->fPlane[face] & 0xFFFF;
        const TReal32 distance = iMap->plNx[plane] * (aRenderer.iEyeX - aOffsetX) +
                                 iMap->plNy[plane] * (aRenderer.iEyeY - aOffsetY) +
                                 iMap->plNz[plane] * (aRenderer.iEyeZ - aOffsetZ) - iMap->plD[plane];
        if ((distance >= 0) != (iMap->fSide[face] == 0)) continue;
        const TInt first = iMap->fFirstV[face];
        const TInt offset = face * 4;
        for (TInt i = 0; i < count; i++)
            {
            const TInt vertex = iMap->fvert[first + i] & 0xFFFF;
            const TReal32 x = iMap->vx[vertex] + aOffsetX;
            const TReal32 y = iMap->vy[vertex] + aOffsetY;
            const TReal32 z = iMap->vz[vertex] + aOffsetZ;
            positions[i * 3] = (GLfloat)x;
            positions[i * 3 + 1] = (GLfloat)y;
            positions[i * 3 + 2] = (GLfloat)z;
            coordinates[i * 2] = (GLfloat)((iMap->fS[offset] * (x - aOffsetX) +
                                             iMap->fS[offset + 1] * (y - aOffsetY) +
                                             iMap->fS[offset + 2] * (z - aOffsetZ) +
                                             iMap->fS[offset + 3]) /
                                            GlesMax(1.0f, (TReal32)iMap->texW[tex]));
            coordinates[i * 2 + 1] = (GLfloat)((iMap->fT[offset] * (x - aOffsetX) +
                                                 iMap->fT[offset + 1] * (y - aOffsetY) +
                                                 iMap->fT[offset + 2] * (z - aOffsetZ) +
                                                 iMap->fT[offset + 3]) /
                                                GlesMax(1.0f, (TReal32)iMap->texH[tex]));
            }
        if (boundTexture != tex) { BindMapTexture(tex); boundTexture = tex; }
        iGlVertexPointer(3, GL_FLOAT, 0, positions);
        iGlTexCoordPointer(2, GL_FLOAT, 0, coordinates);
        iGlDrawArrays(GL_TRIANGLE_FAN, 0, count);
        }
    }

void CGlesRenderer::DrawMesh(CRenderer& aRenderer, const TModelMesh& aMesh,
                             const TReal32* aMatrix, TInt aBaseLevel,
                             TBool aMirror, TBool aByNormals)
    {
    (void)aRenderer;
    if (!iReady || !aMatrix || !iModelTextures ||
        aMesh.iVertexCount > KMaxGlesMeshVerts) return;
    static GLfloat positions[KMaxGlesMeshTriangles * 3 * 3];
    static GLfloat coordinates[KMaxGlesMeshTriangles * 3 * 2];
    static GLubyte colors[KMaxGlesMeshTriangles * 3 * 4];

    const TInt level = GlesClampInt(aBaseLevel, 0, 63);
    const GLubyte shade = (GLubyte)(48 + level * 3);
    for (TInt material = 0; material < aMesh.iMaterialCount; material++)
        {
        const TInt tex = aMesh.iMaterial[material];
        if (tex < 0 || tex >= iModelTextureCount || !iModelTextures[tex]) continue;
        iGlBindTexture(GL_TEXTURE_2D, iModelTextures[tex]);
        const TInt triangles = aMesh.iTriangleLength[material];
        const TInt16* indices = aMesh.iTriangles[material];
        TInt emitted = 0;
        for (TInt t = 0; t < triangles && emitted + 3 <= KMaxGlesMeshTriangles; t++)
            {
            const TInt16* triangle = indices + t * 12;
            const TReal32 u[3] = { (TReal32)triangle[2], (TReal32)triangle[6], (TReal32)triangle[10] };
            const TReal32 v[3] = { (TReal32)triangle[3], (TReal32)triangle[7], (TReal32)triangle[11] };
            const TReal32 width = GlesMax(1.0f, (TReal32)CModel::iModelTextureWidth[tex]);
            const TReal32 height = GlesMax(1.0f, (TReal32)CModel::iModelTextureHeight[tex]);
            for (TInt corner = 0; corner < 3; corner++)
                {
                const TInt vertex = triangle[corner * 4] & 0xFFFF;
                const TInt matrixOffset = aMesh.iVertexBone[vertex] * 12;
                const TReal32 px = aMesh.iVertex[vertex * 3];
                const TReal32 py = aMesh.iVertex[vertex * 3 + 1];
                const TReal32 pz = aMesh.iVertex[vertex * 3 + 2];
                positions[emitted * 3] = (GLfloat)(aMatrix[matrixOffset] * px +
                    aMatrix[matrixOffset + 1] * py + aMatrix[matrixOffset + 2] * pz +
                    aMatrix[matrixOffset + 3]);
                positions[emitted * 3 + 1] = (GLfloat)(aMatrix[matrixOffset + 4] * px +
                    aMatrix[matrixOffset + 5] * py + aMatrix[matrixOffset + 6] * pz +
                    aMatrix[matrixOffset + 7]);
                positions[emitted * 3 + 2] = (GLfloat)(aMatrix[matrixOffset + 8] * px +
                    aMatrix[matrixOffset + 9] * py + aMatrix[matrixOffset + 10] * pz +
                    aMatrix[matrixOffset + 11]);
                coordinates[emitted * 2] = (GLfloat)(u[corner] / width);
                coordinates[emitted * 2 + 1] = (GLfloat)(v[corner] / height);
                for (TInt c = 0; c < 4; c++) colors[emitted * 4 + c] = shade;
                emitted++;
                }
            }
        if (!emitted) continue;
        iGlVertexPointer(3, GL_FLOAT, 0, positions);
        iGlTexCoordPointer(2, GL_FLOAT, 0, coordinates);
        iGlColorPointer(4, GL_UNSIGNED_BYTE, 0, colors);
        iGlEnableClientState(GL_COLOR_ARRAY);
        iGlDrawArrays(GL_TRIANGLES, 0, emitted);
        iGlDisableClientState(GL_COLOR_ARRAY);
        }
    (void)aMirror;
    (void)aByNormals;
    }

void CGlesRenderer::Blit(TUint16* aDestination, TInt aWidth, TInt aHeight)
    {
    if (!iReady || !aDestination || !iReadBuffer) return;
    if (aWidth <= 0 || aHeight <= 0 || aWidth > iWidth || aHeight > iHeight) return;
    iGlFinish();
    iGlReadPixels(0, 0, aWidth, aHeight, GL_RGBA, GL_UNSIGNED_BYTE, iReadBuffer);
    for (TInt y = 0; y < aHeight; y++)
        {
        const TInt sourceRow = (iHeight - 1 - y) * aWidth * 4;
        TInt destination = y * aWidth;
        for (TInt x = 0; x < aWidth; x++)
            {
            const TInt source = sourceRow + x * 4;
            const TUint16 pixel = (TUint16)(((iReadBuffer[source] >> 3) << 11) |
                                            ((iReadBuffer[source + 1] >> 2) << 5) |
                                            (iReadBuffer[source + 2] >> 3));
            aDestination[destination++] = pixel;
            }
        }
    }
