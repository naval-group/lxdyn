/*
 * ImmersedSurfaceForceModel.hpp
 *
 *  Created on: Oct 2, 2014
 *      Author: cady
 */

#pragma once

#include "xdyn/force_models/SurfaceForceModel.hpp"

/** \brief This class implemented SurfaceForceModel's begin & end methods
 */
class ImmersedSurfaceForceModel : public SurfaceForceModel {
public:
    ImmersedSurfaceForceModel(
        const std::string& name,
        const std::string& body_name,
        const EnvironmentAndFrames& env);

private:
    ImmersedSurfaceForceModel();
    FacetIterator begin(const MeshIntersectorPtr& intersector) const override;
    FacetIterator end(const MeshIntersectorPtr& intersector) const override;
};
