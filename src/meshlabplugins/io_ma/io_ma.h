#ifndef MAIO_PLUGIN_H
#define MAIO_PLUGIN_H
#include <common/plugins/interfaces/io_plugin.h>
#include <common/ml_document/mesh_model.h>
class MAIOPlugin : public QObject, public IOPlugin
{
	Q_OBJECT
	MESHLAB_PLUGIN_IID_EXPORTER(IO_PLUGIN_IID)
	Q_INTERFACES(IOPlugin)
public:
	QString pluginName() const;
	std::list<FileFormat> importFormats() const;
	std::list<FileFormat> exportFormats() const;
	void exportMaskCapability(const QString &format, int &capability, int &defaultBits) const;
	void open(const QString &formatName, const QString &fileName, MeshModel &m, int& mask,const RichParameterList & par, vcg::CallBackPos *cb=0);
	void save(const QString &formatName, const QString &fileName, MeshModel &m, const int mask, const RichParameterList & par, vcg::CallBackPos *cb=0);
	RichParameterList initPreOpenParameter(const QString &formatName) const;
};
#endif
