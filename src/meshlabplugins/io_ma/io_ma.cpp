// Maya ASCII (.ma) polygon mesh importer for MeshLab.
// Reads mesh nodes (vertices .vt, edges .ed, polyFaces .fc, UVs .uvst[0].uvsp)
// and applies the transform hierarchy (.t/.r/.s). NURBS, history nodes,
// deformers, materials, lights and cameras are ignored.
#include <Qt>
#include "io_ma.h"
#include <vcg/complex/append.h>
#include <vcg/math/matrix44.h>
#include <map>
#include <vector>
#include <string>
#include <cmath>

using namespace std;
using namespace vcg;

namespace {
struct Xform {
	string parent;
	double t[3] = {0,0,0};
	double r[3] = {0,0,0}; // degrees, XYZ order
	double s[3] = {1,1,1};
};
struct MeshData {
	string parent;
	map<int, Point3d> verts;
	map<int, pair<int,int>> edges;
	vector<vector<int>> faces;      // vertex indices per face
	vector<vector<int>> faceUVs;    // uv indices per face corner (may be empty)
	map<int, pair<double,double>> uvs;
};

// split file into statements terminated by ';' outside quotes, comments removed
vector<string> statements(const string& text)
{
	vector<string> out;
	string cur;
	bool inQuote = false;
	for (size_t i = 0; i < text.size(); ++i) {
		char c = text[i];
		if (inQuote) {
			cur += c;
			if (c == '\\' && i + 1 < text.size()) cur += text[++i];
			else if (c == '"') inQuote = false;
			continue;
		}
		if (c == '"') { inQuote = true; cur += c; continue; }
		if (c == '/' && i + 1 < text.size() && text[i+1] == '/') {
			while (i < text.size() && text[i] != '\n') ++i;
			continue;
		}
		if (c == ';') { out.push_back(cur); cur.clear(); continue; }
		cur += c;
	}
	if (!cur.empty()) out.push_back(cur);
	return out;
}

// tokenize respecting quoted strings (quotes stripped)
vector<string> tokens(const string& st)
{
	vector<string> out;
	size_t i = 0;
	while (i < st.size()) {
		while (i < st.size() && isspace((unsigned char)st[i])) ++i;
		if (i >= st.size()) break;
		if (st[i] == '"') {
			size_t j = st.find('"', i + 1);
			if (j == string::npos) j = st.size();
			out.push_back(st.substr(i + 1, j - i - 1));
			i = j + 1;
		} else {
			size_t j = i;
			while (j < st.size() && !isspace((unsigned char)st[j])) ++j;
			out.push_back(st.substr(i, j - i));
			i = j;
		}
	}
	return out;
}

// parse ".vt[12:34]" / ".vt[5]" -> base name and range; false if no range
bool parseRange(const string& attr, string& base, int& lo, int& hi)
{
	size_t lb = attr.rfind('[');
	size_t rb = attr.rfind(']');
	if (lb == string::npos || rb == string::npos || rb < lb) return false;
	base = attr.substr(0, lb);
	string inside = attr.substr(lb + 1, rb - lb - 1);
	size_t colon = inside.find(':');
	try {
		if (colon == string::npos) { lo = hi = stoi(inside); }
		else { lo = stoi(inside.substr(0, colon)); hi = stoi(inside.substr(colon + 1)); }
	} catch (...) { return false; }
	return true;
}

Matrix44d xformMatrix(const Xform& x)
{
	const double d = M_PI / 180.0;
	Matrix44d T, Rx, Ry, Rz, S;
	T.SetTranslate(x.t[0], x.t[1], x.t[2]);
	Rx.SetRotateRad(x.r[0] * d, Point3d(1,0,0));
	Ry.SetRotateRad(x.r[1] * d, Point3d(0,1,0));
	Rz.SetRotateRad(x.r[2] * d, Point3d(0,0,1));
	S.SetScale(x.s[0], x.s[1], x.s[2]);
	// Maya default rotation order XYZ: R = Rz * Ry * Rx applied to column vector
	return T * Rz * Ry * Rx * S;
}

Matrix44d worldMatrix(const string& name, const map<string, Xform>& xforms, int depth = 0)
{
	auto it = xforms.find(name);
	if (it == xforms.end() || depth > 64) { Matrix44d I; I.SetIdentity(); return I; }
	Matrix44d local = xformMatrix(it->second);
	if (it->second.parent.empty()) return local;
	return worldMatrix(it->second.parent, xforms, depth + 1) * local;
}
} // namespace

QString MAIOPlugin::pluginName() const { return "IOMA"; }

std::list<FileFormat> MAIOPlugin::importFormats() const
{
	return {FileFormat("Maya ASCII", tr("MA"))};
}

std::list<FileFormat> MAIOPlugin::exportFormats() const { return {}; }

void MAIOPlugin::exportMaskCapability(const QString&, int& capability, int& defaultBits) const
{
	capability = defaultBits = 0;
}

RichParameterList MAIOPlugin::initPreOpenParameter(const QString&) const
{
	return RichParameterList();
}

void MAIOPlugin::save(const QString& formatName, const QString&, MeshModel&, const int, const RichParameterList&, CallBackPos*)
{
	wrongSaveFormat(formatName);
}

void MAIOPlugin::open(const QString& formatName, const QString& fileName, MeshModel& m, int& mask, const RichParameterList&, CallBackPos* cb)
{
	if (formatName.toUpper() != tr("MA")) { wrongOpenFormat(formatName); return; }
	mask = 0;
	if (cb) (*cb)(0, "Loading Maya ASCII...");

	QFile f(fileName);
	if (!f.open(QIODevice::ReadOnly))
		throw MLException("Cannot open Maya ASCII file");
	string text = f.readAll().toStdString();
	if (text.find("Maya ASCII") == string::npos && text.find("createNode") == string::npos)
		throw MLException("Not a Maya ASCII (.ma) file. Binary .mb files are not supported.");

	map<string, Xform> xforms;
	vector<MeshData> meshes;
	string curNode, curType;
	MeshData* curMesh = nullptr;

	for (const string& st : statements(text)) {
		vector<string> tk = tokens(st);
		if (tk.empty()) continue;
		if (tk[0] == "createNode" && tk.size() >= 2) {
			curType = tk[1];
			curNode.clear();
			string parent;
			for (size_t i = 2; i + 1 < tk.size(); ++i) {
				if (tk[i] == "-n" || tk[i] == "-name") curNode = tk[i+1];
				if (tk[i] == "-p" || tk[i] == "-parent") parent = tk[i+1];
			}
			curMesh = nullptr;
			if (curType == "transform" && !curNode.empty()) {
				Xform x; x.parent = parent;
				xforms[curNode] = x;
			} else if (curType == "mesh") {
				meshes.push_back(MeshData());
				curMesh = &meshes.back();
				curMesh->parent = parent;
			}
			continue;
		}
		if (tk[0] != "setAttr") continue;
		// find attribute token (first starting with '.')
		size_t ai = 0;
		while (ai < tk.size() && (tk[ai].empty() || tk[ai][0] != '.')) ++ai;
		if (ai >= tk.size()) continue;
		string attr = tk[ai];
		// values: tokens after attr, skipping -type <name>
		vector<string> vals;
		for (size_t i = ai + 1; i < tk.size(); ++i) {
			if (tk[i] == "-type" && i + 1 < tk.size()) { ++i; continue; }
			vals.push_back(tk[i]);
		}
		if (curType == "transform" && xforms.count(curNode)) {
			Xform& x = xforms[curNode];
			if (vals.size() >= 3 && attr == ".t") { x.t[0]=stod(vals[0]); x.t[1]=stod(vals[1]); x.t[2]=stod(vals[2]); }
			else if (vals.size() >= 3 && attr == ".r") { x.r[0]=stod(vals[0]); x.r[1]=stod(vals[1]); x.r[2]=stod(vals[2]); }
			else if (vals.size() >= 3 && attr == ".s") { x.s[0]=stod(vals[0]); x.s[1]=stod(vals[1]); x.s[2]=stod(vals[2]); }
			continue;
		}
		if (!curMesh) continue;
		string base; int lo = 0, hi = 0;
		if (!parseRange(attr, base, lo, hi)) continue;
		if (base == ".vt") {
			int idx = lo;
			for (size_t i = 0; i + 2 < vals.size(); i += 3, ++idx)
				curMesh->verts[idx] = Point3d(stod(vals[i]), stod(vals[i+1]), stod(vals[i+2]));
		} else if (base == ".ed") {
			int idx = lo;
			for (size_t i = 0; i + 2 < vals.size(); i += 3, ++idx)
				curMesh->edges[idx] = {stoi(vals[i]), stoi(vals[i+1])};
		} else if (base == ".uvst[0].uvsp") {
			int idx = lo;
			for (size_t i = 0; i + 1 < vals.size(); i += 2, ++idx)
				curMesh->uvs[idx] = {stod(vals[i]), stod(vals[i+1])};
		} else if (base == ".fc") {
			size_t i = 0;
			vector<int> lastFace;
			while (i < vals.size()) {
				if (vals[i] == "f" && i + 1 < vals.size()) {
					int n = stoi(vals[i+1]);
					vector<int> face;
					for (int k = 0; k < n && i + 2 + k < vals.size(); ++k) {
						int e = stoi(vals[i + 2 + k]);
						if (e >= 0) { auto it = curMesh->edges.find(e); if (it != curMesh->edges.end()) face.push_back(it->second.first); }
						else { auto it = curMesh->edges.find(-e - 1); if (it != curMesh->edges.end()) face.push_back(it->second.second); }
					}
					if ((int)face.size() == n && n >= 3) {
						curMesh->faces.push_back(face);
						curMesh->faceUVs.push_back({});
						lastFace = face;
					}
					i += 2 + n;
				} else if (vals[i] == "mu" && i + 1 < vals.size()) {
					// mu <uvSet> <count> <uv indices...>
					int cnt = stoi(vals[i+2 < vals.size() ? i+2 : i+1]);
					if (!curMesh->faceUVs.empty() && i + 2 < vals.size()) {
						vector<int> uvs;
						for (int k = 0; k < cnt && i + 3 + k < vals.size(); ++k)
							uvs.push_back(stoi(vals[i + 3 + k]));
						curMesh->faceUVs.back() = uvs;
					}
					i += 3 + cnt;
				} else if ((vals[i] == "h" || vals[i] == "mc") && i + 1 < vals.size()) {
					i += 2 + stoi(vals[i+1]);
				} else {
					++i;
				}
			}
		}
	}

	size_t totalFaces = 0;
	bool anyUV = false;
	for (auto& md : meshes) {
		totalFaces += md.faces.size();
		if (!md.uvs.empty()) anyUV = true;
	}
	if (totalFaces == 0)
		throw MLException("No polygon mesh found in Maya ASCII file (NURBS/history-only scenes are not supported).");

	mask |= tri::io::Mask::IOM_VERTCOORD | tri::io::Mask::IOM_FACEINDEX;
	if (anyUV) mask |= tri::io::Mask::IOM_WEDGTEXCOORD;
	m.enable(mask);

	for (auto& md : meshes) {
		if (md.faces.empty() || md.verts.empty()) continue;
		Matrix44d W = worldMatrix(md.parent, xforms);
		map<int,int> remap;
		auto base = tri::Allocator<CMeshO>::AddVertices(m.cm, (int)md.verts.size());
		int vi = 0;
		for (auto& kv : md.verts) {
			remap[kv.first] = vi;
			Point3d p = W * kv.second;
			(base + vi)->P() = Point3m((float)p[0], (float)p[1], (float)p[2]);
			++vi;
		}
		// count triangles (fan triangulation)
		size_t tris = 0;
		for (auto& fc : md.faces) tris += fc.size() - 2;
		auto fbase = tri::Allocator<CMeshO>::AddFaces(m.cm, (int)tris);
		size_t fi = 0;
		for (size_t fidx = 0; fidx < md.faces.size(); ++fidx) {
			auto& fc = md.faces[fidx];
			auto& fuv = md.faceUVs[fidx];
			for (size_t k = 1; k + 1 < fc.size(); ++k) {
				int cornerIdx[3] = {0, (int)k, (int)k + 1};
				auto& face = *(fbase + fi++);
				for (int c = 0; c < 3; ++c) {
					face.V(c) = &*(base + remap[fc[cornerIdx[c]]]);
					if (anyUV && cornerIdx[c] < (int)fuv.size()) {
						auto it = md.uvs.find(fuv[cornerIdx[c]]);
						if (it != md.uvs.end())
							face.WT(c).P() = Point2m((float)it->second.first, (float)it->second.second);
					}
				}
			}
		}
	}
	if (cb) (*cb)(99, "Done");
}
