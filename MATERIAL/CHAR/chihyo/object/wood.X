xof 0302txt 0064
// LWS2X generated file 
// (LWS2X (C)1996-1998 A.Koizuka/Bio_100%  mailto:koizuka@ss.iij4u.or.jp )
// http://www.ss.iij4u.or.jp/~koizuka/

template Header {
 <3D82AB43-62DA-11cf-AB39-0020AF71E433>
 WORD major;
 WORD minor;
 DWORD flags;
}

template Vector {
 <3D82AB5E-62DA-11cf-AB39-0020AF71E433>
 FLOAT x;
 FLOAT y;
 FLOAT z;
}

template Coords2d {
 <F6F23F44-7686-11cf-8F52-0040333594A3>
 FLOAT u;
 FLOAT v;
}

template Matrix4x4 {
 <F6F23F45-7686-11cf-8F52-0040333594A3>
 array FLOAT matrix[16];
}

template ColorRGBA {
 <35FF44E0-6C7C-11cf-8F52-0040333594A3>
 FLOAT red;
 FLOAT green;
 FLOAT blue;
 FLOAT alpha;
}

template ColorRGB {
 <D3E16E81-7835-11cf-8F52-0040333594A3>
 FLOAT red;
 FLOAT green;
 FLOAT blue;
}

template IndexedColor {
 <1630B820-7842-11cf-8F52-0040333594A3>
 DWORD index;
 ColorRGBA indexColor;
}

template Boolean {
 <4885AE61-78E8-11cf-8F52-0040333594A3>
 WORD truefalse;
}

template Boolean2d {
 <4885AE63-78E8-11cf-8F52-0040333594A3>
 Boolean u;
 Boolean v;
}

template MaterialWrap {
 <4885AE60-78E8-11cf-8F52-0040333594A3>
 Boolean u;
 Boolean v;
}

template TextureFilename {
 <A42790E1-7810-11cf-8F52-0040333594A3>
 STRING filename;
}

template Material {
 <3D82AB4D-62DA-11cf-AB39-0020AF71E433>
 ColorRGBA faceColor;
 FLOAT power;
 ColorRGB specularColor;
 ColorRGB emissiveColor;
 [...]
}

template MeshFace {
 <3D82AB5F-62DA-11cf-AB39-0020AF71E433>
 DWORD nFaceVertexIndices;
 array DWORD faceVertexIndices[nFaceVertexIndices];
}

template MeshFaceWraps {
 <4885AE62-78E8-11cf-8F52-0040333594A3>
 DWORD nFaceWrapValues;
 Boolean2d faceWrapValues;
}

template MeshTextureCoords {
 <F6F23F40-7686-11cf-8F52-0040333594A3>
 DWORD nTextureCoords;
 array Coords2d textureCoords[nTextureCoords];
}

template MeshMaterialList {
 <F6F23F42-7686-11cf-8F52-0040333594A3>
 DWORD nMaterials;
 DWORD nFaceIndexes;
 array DWORD faceIndexes[nFaceIndexes];
 [Material]
}

template MeshNormals {
 <F6F23F43-7686-11cf-8F52-0040333594A3>
 DWORD nNormals;
 array Vector normals[nNormals];
 DWORD nFaceNormals;
 array MeshFace faceNormals[nFaceNormals];
}

template MeshVertexColors {
 <1630B821-7842-11cf-8F52-0040333594A3>
 DWORD nVertexColors;
 array IndexedColor vertexColors[nVertexColors];
}

template Mesh {
 <3D82AB44-62DA-11cf-AB39-0020AF71E433>
 DWORD nVertices;
 array Vector vertices[nVertices];
 DWORD nFaces;
 array MeshFace faces[nFaces];
 [...]
}

Header {
 1;
 0;
 1;
}

Material Matwood_miki {
 0.647059;0.619608;0.513725;1.000000;;
 21.333333;
 0.000000;0.000000;0.000000;;
 0.000000;0.000000;0.000000;;
}
Material Matwood_eda1 {
 1.000000;1.000000;1.000000;1.000000;;
 21.333333;
 0.000000;0.000000;0.000000;;
 0.000000;0.000000;0.000000;;
 TextureFilename {
  "wood_eda.PPM";
 }
}
Mesh {
 24;
 -0.154000;0.237600;0.000000;,
 -0.077000;0.237600;0.133368;,
 0.077000;0.237600;0.133368;,
 0.154000;0.702000;0.000000;,
 -0.077000;0.702000;-0.133368;,
 0.077000;0.702000;-0.133368;,
 0.154000;0.237600;0.000000;,
 0.077000;0.237600;-0.133368;,
 -0.077000;0.237600;-0.133368;,
 -0.154000;0.702000;0.000000;,
 0.077000;0.702000;0.133368;,
 -0.077000;0.702000;0.133368;,
 0.014177;0.001420;0.000792;,
 0.006488;0.001420;0.017439;,
 -0.008889;0.001420;0.017439;,
 -0.016578;0.001420;0.000792;,
 -0.008889;0.001420;-0.015854;,
 0.006488;0.001420;-0.015854;,
 0.000814;0.625932;0.000045;,
 0.000372;0.625932;0.001001;,
 -0.000510;0.625932;0.001001;,
 -0.000952;0.625932;0.000045;,
 -0.000510;0.625932;-0.000910;,
 0.000372;0.625932;-0.000910;;

 14;
 6;12,13,14,15,16,17;,
 4;18,19,13,12;,
 4;19,20,14,13;,
 4;20,21,15,14;,
 4;21,22,16,15;,
 4;22,23,17,16;,
 4;23,18,12,17;,
 6;18,23,22,21,20,19;,
 4;1,11,5,7;,
 4;0,9,3,6;,
 4;2,10,4,8;,
 4;7,5,11,1;,
 4;6,3,9,0;,
 4;8,4,10,2;;

 MeshMaterialList {
  2;
  14;
  0,0,0,0,0,0,0,0,1,1,1,1,1,1;;
  {Matwood_miki}
  {Matwood_eda1}
 }
 MeshNormals {
  20;
  0.000000;-1.000000;0.000000;,
  0.000000;0.000000;1.000000;,
  -0.866025;0.000000;-0.500000;,
  0.000000;0.000000;-1.000000;,
  -0.866025;0.000000;0.500000;,
  0.866025;0.000000;0.500000;,
  0.000000;0.000000;1.000000;,
  0.866025;0.000000;-0.500000;,
  0.875745;0.018739;0.482410;,
  0.351264;0.017893;0.936106;,
  0.538672;0.027439;0.842069;,
  0.999771;0.021392;-0.000004;,
  -0.351237;0.019165;0.936090;,
  -0.538623;0.029390;0.842034;,
  -0.875675;0.021911;0.482404;,
  -0.999687;0.025014;-0.000005;,
  -0.538643;0.027378;-0.842089;,
  -0.538643;0.027378;-0.842089;,
  0.538689;0.025426;-0.842121;,
  0.538689;0.025426;-0.842121;;

  14;
  6;0,0,0,0,0,0;,
  4;8,9,10,11;,
  4;9,12,13,10;,
  4;12,14,15,13;,
  4;14,16,17,15;,
  4;16,18,19,17;,
  4;18,8,11,19;,
  6;8,1,1,14,12,9;,
  4;2,2,2,2;,
  4;3,3,3,3;,
  4;4,4,4,4;,
  4;5,5,5,5;,
  4;6,6,6,6;,
  4;7,7,7,7;;
 }
 MeshTextureCoords {
  24;
  0.000000;1.000000;
  0.000000;1.000000;
  1.000000;1.000000;
  1.000000;0.000000;
  0.000000;0.000000;
  1.000000;0.000000;
  1.000000;1.000000;
  1.000000;1.000000;
  0.000000;1.000000;
  0.000000;0.000000;
  1.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;
  0.000000;0.000000;;
 }
}
