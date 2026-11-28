#ifndef MODELMAKER_H
#define MODELMAKER_H

#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeTorus.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRep_Builder.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Ellipse.hxx>
#include <GeomAPI_PointsToBSpline.hxx>
#include <GC_MakeCircle.hxx>
#include <GC_MakeEllipse.hxx>
#include <GC_MakeSegment.hxx>
#include <gp_Circ.hxx>
#include <gp_Elips.hxx>
#include <AIS_Shape.hxx>
#include <Quantity_Color.hxx>

#include <QVector>

class ModelMaker
{
public:
    /*****************************************************x
     * static Handle(AIS_Shape) make_point(gp_Pnt point)
     * 输入：非参数化点 point
     * 输出：一个可交互顶点，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画线段
     * ***************************************************/
    static Handle(AIS_Shape) make_point(gp_Pnt point) {
        /* Your code here */
        Handle(AIS_Shape) anAisPoint;

        return anAisPoint;
    }

    /*****************************************************x
     * static Handle(AIS_Shape) make_line(gp_Pnt Pnt1, gp_Pnt Pnt2)
     * 输入：端点 Pnt1
     *      端点 Pnt2
     * 输出：一个可交互线段，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画线段
     * 1.取学号倒数第三位数字生成圆颜色：假设学号倒数第三位数字为3，则颜色为
     *   Quantity_Color(0.3, 0.3, 0.3, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_line(gp_Pnt Pnt1, gp_Pnt Pnt2) {
        /* Your code here */
        Handle(AIS_Shape) anAisLine;

        return anAisLine;
    }

    /*****************************************************x
     * static Handle(AIS_Shape) make_circle(gp_Pnt p, Standard_Real r, Standard_Boolean is3D)
     * 输入：圆心点 p
     *      圆半径 r
     *      布尔值 is3D
     * 输出：一个可交互圆，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画圆
     * 1.判断是否是3D绘图，如果不是以世界坐标系z轴方向创建局部坐标系，在此坐标系中创建圆
     * 2.否则取学号末尾三位数字作为坐标实体从而创建方向D，以点p和方向D创建坐标系，
     *   在此坐标系中创建圆，例：假设学号以123结尾，则坐标为（2, 1, 3）
     * 3.取学号倒数第二位数字生成圆颜色：假设学号倒数第二位数字为2，则颜色为
     *   Quantity_Color(0.2, 0.2, 0.2, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_circle(gp_Pnt p, Standard_Real r, Standard_Boolean is3D) {
        /* Your code here */
        Handle(AIS_Shape) anAisCircle;

        return anAisCircle;
    }

    /*****************************************************x
     * static Handle(AIS_Shape) make_elips(gp_Pnt p, Standard_Real r1, Standard_Boolean is3D)
     * 输入：椭圆中心点 p
     *      椭圆长半径 r1
     *      布尔值 is3D
     * 输出：一个可交互椭圆，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画椭圆
     * 1.取学号末位数字a计算椭圆短体半径 r2 = r1 / (a / 5.0 + 1.5)
     * 2.判断是否是3D绘图，如果不是以世界坐标系z轴方向创建局部坐标系，在此坐标系中创建椭圆
     * 3.取学号末尾三位数字作为坐标实体从而创建方向D，以点p和方向D创建坐标系，
     *   在此坐标系中创建椭圆，例：假设学号以123结尾，则坐标为（2, 3, 1）
     * 4.取学号末尾位数字生成椭圆颜色：假设学号末尾位数字为3，则颜色为
     *   Quantity_Color(0.3, 0.3, 0.3, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_elips(gp_Pnt p, Standard_Real r1，, Standard_Boolean is3D) {
        /* Your code here */
        Handle(AIS_Shape) anAisEllips;

        return anAisEllips;
    }

    /*****************************************************x
     * static Handle(AIS_Shape) make_BSpline(QVector<gp_Pnt> aPoints)
     * 输入：控制点数组 QVector<gp_Pnt> aPoints
     * 输出：一个可交互B样条，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画B样条曲线
     * 1.取学号末尾三位数字生成B样条颜色：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.2, 0.1, 0.3, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_BSpline(QVector<gp_Pnt> aPoints) {
        /* Your code here */
        Handle(AIS_Shape) anAisSpline;

        return anAisSpline;
    }

    /*****************************************************x
     * static Handle(AIS_Shape) make_box(gp_Pnt Pnt1, gp_Pnt Pnt2)
     * 输入：长方体顶点 Pnt1
     *      Pnt1 对角顶点 Pnt2
     * 输出：一个可交互长方体，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画长方体
     * 1.取学号末尾三位数字生成长方体颜色：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.2, 0.3, 0.1, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_box(gp_Pnt Pnt1, gp_Pnt Pnt2){
        /* Your code here */
        Handle(AIS_Shape) anAisBox;

        return anAisBox;
    }

    /*****************************************************x
     * static Handle(AIS_Shape) make_cylinder(gp_Pnt p, Standard_Real H)
     * 输入：圆柱体地面中心点 p
     *      圆柱体高 H
     * 输出：一个可交互圆柱体，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画圆柱体
     * 1.取学号末位数字a计算圆柱体地面半径 R = H / (a + 1.0)
     * 2.取学号末尾三位数字作为坐标实体从而创建方向D，以点p和方向D创建坐标系，
     *   在此坐标系中创建圆柱体，例：假设学号以123结尾，则坐标为（3, 2, 1）
     * 3.取学号末尾三位数字生成圆柱体颜色：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.3, 0.2, 0.1, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_cylinder(gp_Pnt p, Standard_Real H) {
        /* Your code here */
        Handle(AIS_Shape) anAisCylinder;

        return anAisCylinder;
    }

    /*****************************************************x
     * static Handle(AIS_Shape) make_cone(gp_Pnt p, Standard_Real R)
     * 输入：圆锥体地面中心点 p
     *      圆锥体地面半径 R
     * 输出：一个可交互圆锥体，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画圆锥体
     * 1.取学号末位数字a计算圆锥体高度 H = R + a
     * 2.取学号末尾三位数字作为坐标实体从而创建方向D，以点p和方向D创建坐标系，
     *   在此坐标系中创建圆锥体，例：假设学号以123结尾，则坐标为（3, 1, 2）
     * 3.取学号末尾三位数字生成圆锥体颜色，例：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.3, 0.1, 0.2, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_cone(gp_Pnt p, Standard_Real R) {
        /* Your code here */
        Handle(AIS_Shape) anAisCone;

        return anAisCone;
    }

    /*****************************************************x
     * static Handle(AIS_Shape) make_sphere(gp_Pnt center, Standard_Real R)
     * 输入：球体中心点 center
     *      球体半径 R
     * 输出：一个可交互球体，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画球体
     * 1.取学号末尾三位数字生成球体颜色：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.1, 0.3, 0.2, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_sphere(gp_Pnt center, Standard_Real R) {
        /* Your code here */
        Handle(AIS_Shape) anAisSphere;

        return anAisSphere;
    }

    /*****************************************************x
     * static Handle(AIS_Shape) make_torus(gp_Pnt center, Standard_Real R1)
     * 输入：圆环体中心点 center
     *      圆环体中心环半径 R1
     * 输出：一个可交互圆环体，类型为 AIS_Shape
     *
     * TODO: 调用OCC类和方法，实现画圆环体
     * 1.取学号末位数字a计算圆环体截面半径 R2 = R1 / (a + 1.0)
     * 2.取学号末尾三位数字作为坐标实体从而创建方向D，以点p和方向D创建坐标系，
     *   在此坐标系中创建圆环体，例：假设学号以123结尾，则坐标为（1, 2, 3）
     * 3.取学号末尾三位数字生成圆环体颜色：假设学号以123结尾，则颜色为
     *   Quantity_Color(0.1, 0.2, 0.3, Quantity_TOC_RGB)
     * ***************************************************/
    static Handle(AIS_Shape) make_torus(gp_Pnt center, Standard_Real R1) {
        /* Your code here */
        Handle(AIS_Shape) anAisTorus;

        return anAisTorus;
    }
};

#endif // MODELMAKER_H
