# BaseCrossDx12(授業用 lesson ブランチ)
DirectX12用のBaseCrossフレームワークで作る、授業のサンプルです。  
このブランチには、授業で使うものだけが入っています。  
  
- `Samples/Libs` …… BaseCrossDx12 のライブラリ  
- `Samples/Assets` …… 画像・モデルなどの素材  
- `Samples/Lesson00` 〜 `Samples/Lesson28` …… 各回のサンプル  
- `Samples/Appendix01` 〜 `Samples/Appendix04` …… 応用編のサンプル  
- `Samples/Shader01` …… シェーダー編のサンプル  
  
## ダウンロードのしかた
次のどちらかで取得してください。  
  
1. git でクローンする  
```
git clone -b lesson --single-branch https://github.com/yasyamanoi/BaseCrossDx12.git
```
2. GitHub のページでブランチを「lesson」に切り替え、「Code」→「Download ZIP」を押す  
  
ソリューションは各サンプルのディレクトリ内にあります(VS2022 用と VS2026 用)。  
フォルダの並びは変えないでください。各サンプルは `Samples/Libs` を相対パスで参照しています。  
  
## 音の素材について
音の素材(`.wav`)は利用条件のため、このリポジトリには入っていません。  
授業で指示されたものを、各サンプルの `media/Sounds` に置いてください。  
  
## ライセンス
「BaseCrossDx12」のライセンスは「MITライセンス」となります。  
改変など自由ですが、くれぐれもご自分の責任においてお使いください。  
DirectXTexはマイクロソフト社のライセンスです。「MITライセンス」  
また、DirectX-Graphics-Samplesのサンプルをかなりな部分で参考にしています。「MITライセンス」  
物理エンジンに「NVIDIA PhysX」を使用しています。こちらは「BSD 3-Clause License」となります。  
モデル読み込みライブラリに「Open Asset Import Library (assimp)」を使用しています。  
そちらのライセンスは  
https://github.com/assimp/assimp/tree/master?tab=License-1-ov-file#readme  
となります。  
