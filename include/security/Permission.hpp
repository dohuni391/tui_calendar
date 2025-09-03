#ifndef PERMISSION_HPP
#define PERMISSION_HPP

#include "calendar/User.hpp"

class Permission {
public:
    // Check if user has permission to add events
    static bool canAddEvent(const User& user) {
        return user.getRole() != User::Role::GUEST;
    }
    
    // Check if user has permission to edit events
    static bool canEditEvent(const User& user, const User& eventOwner) {
        return user.getRole() == User::Role::ADMIN || 
               (user.getRole() == User::Role::USER && user.getUsername() == eventOwner.getUsername());
    }
    
    // Check if user has permission to remove events
    static bool canRemoveEvent(const User& user, const User& eventOwner) {
        return user.getRole() == User::Role::ADMIN || 
               (user.getRole() == User::Role::USER && user.getUsername() == eventOwner.getUsername());
    }
    
    // Check if user has permission to view private events
    static bool canViewPrivateEvent(const User& user, const User& eventOwner) {
        return user.getRole() == User::Role::ADMIN || 
               (user.getRole() == User::Role::USER && user.getUsername() == eventOwner.getUsername());
    }
};

#endif // PERMISSION_HPP
