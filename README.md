# MessageBox-with-Checkbox - 深色模式无极限！
<img width="1600" height="900" alt="image" src="https://github.com/user-attachments/assets/dee4d005-ed09-4b7a-a41c-e08b2c49cab8" />
<img width="1600" height="900" alt="image" src="https://github.com/user-attachments/assets/1e7814ef-5e6f-43f8-b44c-9e53255fa7f6" />
这是一个代码模板，用系统原生消息框`MessageBoxExW`实现的带Mica效果和复选框的对话框示例。

****
## 目录（政治三大设问角度）
* [它是什么？](#是什么)
* [它能干啥？](#为什么)
* [它怎么用？](#怎么做)
  
### 是什么
这依旧是一个可直接编译执行的代码模板。
我们可以使用`ShowMessageBoxThread`函数直接调用它们，**能够通过`MB_HELP`属性启用复选框，设置checkbox的字符串就是复选框的文本**。

### 为什么
程序使用未公开函数`RtlGetVersion`检测系统版本是否支持`MICA`效果。如果是深色模式，就用`DwmExtendFrameIntoClientArea`将标题栏穿透客户区（必需的），不同的系统版本有不同的需求。
最后使用`DwmSetWindowAttribute`的1029（`DWMWA_MICA_EFFECT`）号功能，启用`MICA`效果。
程序模拟了“客户区融合标题栏”的功能，详细信息参见：[Microsoft Learn](https://learn.microsoft.com/zh-cn/windows/win32/dwm/blur-ovw)。

### 怎么做
用`ShowMessageBoxThread`函数调用它，同`MessageBoxW`一样，这也会阻塞进程。
可以按住客户去拖动窗口，邮件客户区弹出系统菜单（和标题栏一模一样）。
***
野生坤坤没头像出品，搬运请标明来源！（发布也是！）http://www.yeskunkun.cn/
