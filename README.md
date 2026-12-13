# BaseCrossDx12(授業用 lesson ブランチ)
DirectX12用のBaseCrossフレームワークで作る、授業のサンプルです。  
このブランチには、授業で使うものだけが入っています。  
  
## テキスト
授業のテキストはこちらです。サンプルはテキストと合わせて使ってください。  
https://wiztamura.github.io/basecross-textbook/index.html  
  
## 入っているもの
- `Samples/Libs` …… BaseCrossDx12 のライブラリ  
- `Samples/Assets` …… 画像・モデルなどの素材  
- `Samples/Lesson00` 〜 `Samples/Lesson28` …… 各回のサンプル  
- `Samples/Appendix01` 〜 `Samples/Appendix04` …… 応用編のサンプル  
- `Samples/Shader01` 〜 `Samples/Shader02` …… シェーダー編のサンプル  
  
## ダウンロードのしかた
次のどちらかで取得してください。  
  
1. git でクローンする  
```
git clone -b lesson --single-branch https://github.com/yasyamanoi/BaseCrossDx12.git
```
2. GitHub のページでブランチを「lesson」に切り替え、「Code」→「Download ZIP」を押す  
  
ソリューションは各サンプルのディレクトリ内にあります(VS2022 用と VS2026 用)。  
フォルダの並びは変えないでください。各サンプルは `Samples/Libs` を相対パスで参照しています。  
  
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
