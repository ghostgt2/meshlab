#include "glarea_setting.h"
#include <QCoreApplication>

void GLAreaSetting::initGlobalParameterList(RichParameterList& defaultGlobalParamSet)
{
	defaultGlobalParamSet.addParam(RichColor(backgroundBotColorParam(),QColor(128,128,255),QCoreApplication::translate("GLAreaSetting", "MeshLab Bottom BackGround Color"),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's BackGround Color(bottom corner)")));
	defaultGlobalParamSet.addParam(RichColor(backgroundTopColorParam(),QColor(  0, 0,   0),QCoreApplication::translate("GLAreaSetting", "MeshLab Top BackGround Color"),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's BackGround Color(top corner)")));
	defaultGlobalParamSet.addParam(RichColor(logAreaColorParam(),   QColor(128,16,16),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's Log Area Color"),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's BackGround Color(bottom corner)")));
	defaultGlobalParamSet.addParam(RichColor(textColorParam(),vcg::Color4b::White,QCoreApplication::translate("GLAreaSetting", "Text Color"),QCoreApplication::translate("GLAreaSetting", "Color of the text used in all the Graphics Window (it should be well different from the background color...)")));


	defaultGlobalParamSet.addParam(RichColor(baseLightAmbientColorParam()	,QColor( 32, 32, 32),QCoreApplication::translate("GLAreaSetting", "MeshLab Base Light Ambient Color"),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's BackGround Color(bottom corner)")));
	defaultGlobalParamSet.addParam(RichColor(baseLightDiffuseColorParam()	,QColor(204,204,204),QCoreApplication::translate("GLAreaSetting", "MeshLab Base Light Diffuse Color"),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's BackGround Color(top corner)")));
	defaultGlobalParamSet.addParam(RichColor(baseLightSpecularColorParam() ,QColor(255,255,255),QCoreApplication::translate("GLAreaSetting", "MeshLab Base Light Specular Color"),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's BackGround Color(bottom corner)")));

	defaultGlobalParamSet.addParam(RichColor(fancyBLightDiffuseColorParam()	,QColor(255,204,204),QCoreApplication::translate("GLAreaSetting", "MeshLab Base Light Diffuse Color"),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's BackGround Color(top corner)")));
	defaultGlobalParamSet.addParam(RichColor(fancyFLightDiffuseColorParam()	,QColor(204,204,255),QCoreApplication::translate("GLAreaSetting", "MeshLab Base Light Diffuse Color"),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's BackGround Color(top corner)")));

	QStringList textureMinFilterModes =  (QStringList() << "Nearest" << "MipMap");
	QStringList textureMagFilterModes =  (QStringList() << "Nearest" << "Linear");
	QStringList textureWrapSTModes =  (QStringList() << "Repeat" << "Mirrored Repeat" << "Clamp to Edge");
	
	defaultGlobalParamSet.addParam(RichEnum(textureMinFilterParam()	, 1,textureMinFilterModes,QCoreApplication::translate("GLAreaSetting", "MeshLab Texture Minification Filtering"),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's BackGround Color(top corner)")));
	defaultGlobalParamSet.addParam(RichEnum(textureMagFilterParam()	, 1,textureMagFilterModes,QCoreApplication::translate("GLAreaSetting", "MeshLab Texture Magnification Filtering"),QCoreApplication::translate("GLAreaSetting", "MeshLab GLarea's BackGround Color(top corner)")));
	defaultGlobalParamSet.addParam(RichEnum(textureWrapSTParam()	, 0,textureWrapSTModes,QCoreApplication::translate("GLAreaSetting", "MeshLab Texture Clamping"),QCoreApplication::translate("GLAreaSetting", "MeshLab Texture Clamping")));
	
	defaultGlobalParamSet.addParam(RichBool(pointDistanceAttenuationParam()	, true,QCoreApplication::translate("GLAreaSetting", "Perspective Varying Point Size"),QCoreApplication::translate("GLAreaSetting", "If true the size of the points is drawn with a size proprtional to the distance from the observer.")));
	defaultGlobalParamSet.addParam(RichBool(pointSmoothParam()	, false,QCoreApplication::translate("GLAreaSetting", "Antialiased Point"),QCoreApplication::translate("GLAreaSetting", "If true the points are drawn with small circles instead of fast squared dots.")));
	defaultGlobalParamSet.addParam(RichFloat(pointSizeParam()	, 2.0, QCoreApplication::translate("GLAreaSetting", "Point Size"),QCoreApplication::translate("GLAreaSetting", "The base size of points when drawn")));

	defaultGlobalParamSet.addParam(RichBool(wheelDirectionParam(), false, QCoreApplication::translate("GLAreaSetting", "Wheel Direction"), QCoreApplication::translate("GLAreaSetting", "If true, inverts the direction of the mouse wheel for zooming in/out in the MeshLab canvas.")));
	defaultGlobalParamSet.addParam(RichBool(showTrackballParam(), true, QCoreApplication::translate("GLAreaSetting", "Show Trackball"), QCoreApplication::translate("GLAreaSetting", "If true, show the trackball on startup.")));
	defaultGlobalParamSet.addParam(RichInt(matrixDecimalPrecisionParam(), 2, QCoreApplication::translate("GLAreaSetting", "Rotation Matrix Precision"), QCoreApplication::translate("GLAreaSetting", "Number of decimal values shown in the rotation matrix")));
}


void GLAreaSetting::updateGlobalParameterSet( const RichParameterList& rps )
{
	logAreaColor = rps.getColor4b(logAreaColorParam());
	backgroundBotColor =  rps.getColor4b(backgroundBotColorParam());
	backgroundTopColor =  rps.getColor4b(backgroundTopColorParam());

	baseLightAmbientColor =  rps.getColor4b(baseLightAmbientColorParam()	);
	baseLightDiffuseColor =  rps.getColor4b(baseLightDiffuseColorParam()	);
	baseLightSpecularColor =  rps.getColor4b(baseLightSpecularColorParam() );

	fancyBLightDiffuseColor =  rps.getColor4b(fancyBLightDiffuseColorParam());
	fancyFLightDiffuseColor =  rps.getColor4b(fancyFLightDiffuseColorParam());

	textureMinFilter = rps.getEnum(this->textureMinFilterParam());
	textureMagFilter = rps.getEnum(this->textureMagFilterParam());
	textureWrapST    = rps.getEnum(this->textureWrapSTParam());

	pointDistanceAttenuation = rps.getBool(this->pointDistanceAttenuationParam());
	pointSmooth = rps.getBool(this->pointSmoothParam());
	pointSize = rps.getFloat(this->pointSizeParam());
	wheelDirection = rps.getBool(this->wheelDirectionParam());
        startupShowTrackball = rps.getBool(showTrackballParam());
	matrixDecimalPrecision = rps.getInt(this->matrixDecimalPrecisionParam());
	currentGlobalParamSet=&rps;
}
