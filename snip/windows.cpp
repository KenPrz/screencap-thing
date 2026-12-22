// SPDX-License-Identifier: GPL-3.0-or-later
#include "windows.h"

#include <QGuiApplication>
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <xcb/xcb.h>

namespace {
template<typename T>
using Reply = std::unique_ptr<T, decltype(&std::free)>;

xcb_atom_t atom(xcb_connection_t* c, const char* name)
{
    auto cookie = xcb_intern_atom(c, 1, qstrlen(name), name);
    Reply<xcb_intern_atom_reply_t> r(
      xcb_intern_atom_reply(c, cookie, nullptr), &std::free);
    return r ? r->atom : xcb_atom_t(XCB_ATOM_NONE);
}

QList<quint32> property(xcb_connection_t* c, xcb_window_t w, xcb_atom_t a)
{
    if (a == XCB_ATOM_NONE) {
        return {};
    }
    auto cookie = xcb_get_property(c, 0, w, a, XCB_ATOM_ANY, 0, 4096);
    Reply<xcb_get_property_reply_t> r(
      xcb_get_property_reply(c, cookie, nullptr), &std::free);
    if (!r || r->format != 32) {
        return {};
    }
    auto* v = static_cast<quint32*>(xcb_get_property_value(r.get()));
    return QList<quint32>(v, v + r->value_len);
}
}

QList<QRect> visibleWindowRects()
{
    auto* x11 = qApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11) {
        return {};
    }
    xcb_connection_t* c = x11->connection();
    const xcb_window_t root =
      xcb_setup_roots_iterator(xcb_get_setup(c)).data->root;

    const auto stateAtom = atom(c, "_NET_WM_STATE");
    const auto hidden = atom(c, "_NET_WM_STATE_HIDDEN");
    const auto typeAtom = atom(c, "_NET_WM_WINDOW_TYPE");
    const auto desktopType = atom(c, "_NET_WM_WINDOW_TYPE_DESKTOP");
    const auto workspaceAtom = atom(c, "_NET_WM_DESKTOP");
    const auto frameAtom = atom(c, "_NET_FRAME_EXTENTS");
    const auto shadowAtom = atom(c, "_GTK_FRAME_EXTENTS");
    const auto current = property(c, root, atom(c, "_NET_CURRENT_DESKTOP"));

    auto windows = property(c, root, atom(c, "_NET_CLIENT_LIST_STACKING"));
    std::reverse(windows.begin(), windows.end());

    QList<QRect> rects;
    for (xcb_window_t w : std::as_const(windows)) {
        const auto workspace = property(c, w, workspaceAtom);
        const bool elsewhere =
          !workspace.isEmpty() && !current.isEmpty() &&
          workspace[0] != 0xFFFFFFFF && workspace[0] != current[0];
        if (elsewhere || property(c, w, stateAtom).contains(hidden) ||
            property(c, w, typeAtom).contains(desktopType)) {
            continue;
        }

        auto attrCookie = xcb_get_window_attributes(c, w);
        auto geomCookie = xcb_get_geometry(c, w);
        auto posCookie = xcb_translate_coordinates(c, w, root, 0, 0);
        Reply<xcb_get_window_attributes_reply_t> attr(
          xcb_get_window_attributes_reply(c, attrCookie, nullptr), &std::free);
        Reply<xcb_get_geometry_reply_t> geom(
          xcb_get_geometry_reply(c, geomCookie, nullptr), &std::free);
        Reply<xcb_translate_coordinates_reply_t> pos(
          xcb_translate_coordinates_reply(c, posCookie, nullptr), &std::free);
        if (!attr || !geom || !pos ||
            attr->map_state != XCB_MAP_STATE_VIEWABLE) {
            continue;
        }

        QRect r(pos->dst_x, pos->dst_y, geom->width, geom->height);
        // Both properties are ordered left, right, top, bottom.
        if (auto e = property(c, w, shadowAtom); e.size() == 4) {
            r.adjust(e[0], e[2], -int(e[1]), -int(e[3]));
        } else if (auto f = property(c, w, frameAtom); f.size() == 4) {
            r.adjust(-int(f[0]), -int(f[2]), f[1], f[3]);
        }
        if (r.isValid()) {
            rects << r;
        }
    }
    return rects;
}
