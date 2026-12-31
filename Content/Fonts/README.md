# Fonts

本目录的字体**不随仓库分发**（Windows 系统字体有版权限制，已在 `.gitignore` 排除）。

UI 使用 `Content/Fonts/simhei.ttf`（黑体）绘制中文。首次运行/编译前，请从本机 `C:\Windows\Fonts` 复制过来：

```powershell
copy "C:\Windows\Fonts\simhei.ttf" "Content\Fonts\simhei.ttf"
# 可选：楷体（菜单标题备用）
copy "C:\Windows\Fonts\simkai.ttf" "Content\Fonts\simkai.ttf"
```

没有字体时 HUD 的中文会缺字/显示为方块（`CangHaiHUD.cpp` 里的 `MakeFont()` 指向 `Content/Fonts/simhei.ttf`）。
