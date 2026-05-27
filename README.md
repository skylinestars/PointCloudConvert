### **点云格式转换**

支持的格式：las、laz、pcd、obj、pcap、ptx、pts、xyz、txt、asc、csv、neu

### 文本格式

其中pts、xyz、txt、asc、csv、neu为文本格式，可自定义，位置、颜色、强度可按需要添加，但是读写慢。

### las、laz

激光雷达数据的工业标准格式，是一种二进制文件格式。由美国摄影测量和遥感学会（[ASPRS](https://www.asprs.org/)）维护。LAS 是遥感行业使用最广泛的点云数据文件格式。
LAZ文件格式是针对LAS文件的无损压缩格式

### pcd

**PCL库官方指定格式。**优点是支持n维点类型扩展机制，发挥PCL的处理性能。
**PCD文件的文件头**用于确定和声明文件中存储点云数据的某种特性，描绘点云的整体信息，必须用ASCII码。
**PCD文件存储的数据**如果以ASCII形式，每点占据一行，用空格键或Tab键分开，没有其他任何字符；**也可以用二进制存储格式**。

### obj

**由Alias|Wavefront Techonologies公司从几何学上定义的3D模型文件格式，是一种文本文件。**

### pcap

**现在流行的Velodyne公司出品的激光雷达默认采集数据的二进制文件格式。**

### ply

**一种由斯坦福大学的Turk等人设计开发的多边形文件格式，因而也被成为斯坦福三角格式。**

### ptx

***.ptx文件采用单独扫描的概念，每个文件中可以有多组点云，一般一站为一组。每组点云都提供了单独的头信息，包括行列数、扫描仪位置、扫描仪主轴和转换矩阵等。基于头信息和存储的点坐标，除了可计算激光点在统一坐标系中的坐标外，还可以恢复每个激光点的扫描信息**

### 用法

```c++
std::string lasFile = "D:/Project/PointCloud/Data/zurich.laz";//文件地址
PointCloudConvert pcc(testFile);
pcc.Run();//开始解析
std::vector<PointData> resultData;
pcc.GetAllPointData(resultData);//获取解析数据
std::cout << resultData.size() << std::endl;
pcc.Save("test1.txt");//将解析后的数据保存到文件中
```





