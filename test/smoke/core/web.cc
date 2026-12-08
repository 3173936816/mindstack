#include <memory>

#include "mindstack/core/web/controller_base.hpp"
#include "mindstack/core/web/service_base.hpp"

namespace
{

class alpha_controller :
    public mindstack::core::web::controller_base<alpha_controller>
{
};

class beta_controller :
    public mindstack::core::web::controller_base<beta_controller>
{
};

class alpha_service :
    public mindstack::core::web::service_base<alpha_service>
{
};

}   // namespace

int main()
{
    using mindstack::core::web::detail::object_base;

    alpha_controller controller;
    beta_controller other_controller;
    alpha_service service;

    // 同一类型的所有实例共享一个类型 id
    if ( controller.get_id() != alpha_controller::id() ) {
        return 1;
    }

    // 不同类型的 id 互不相同
    if ( controller.get_id() == other_controller.get_id() ) {
        return 2;
    }

    if ( controller.get_id() == service.get_id() ) {
        return 3;
    }

    // 通过基类指针访问时 id 保持一致
    object_base::sptr_type base = std::make_shared<alpha_controller>();

    if ( base->get_id() != alpha_controller::id() ) {
        return 4;
    }

    // sptr_type 指向对应的 controller/service 基类
    alpha_controller::sptr_type controller_ptr =
        std::make_shared<alpha_controller>();
    alpha_service::sptr_type service_ptr = std::make_shared<alpha_service>();

    if ( controller_ptr->get_id() != alpha_controller::id() ) {
        return 5;
    }

    if ( service_ptr->get_id() != alpha_service::id() ) {
        return 6;
    }

    return 0;
}
