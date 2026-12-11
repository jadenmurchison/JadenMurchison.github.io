%% ========================================================================
%  TRUSS/Beam ANALYZER: 2D Pin-Jointed Truss/Beam Solver with Failure Prediction
%  ========================================================================
%  Author : Jaden Murchison
%  Origin : Extended from the BU EK301 Truss Design Project (Spring 2026),
%           originally written with Alexis and Loten.
%
%  WHAT IT DOES
%    Given a truss geometry, supports, loads, member cross-sections and
%    materials, this script:
%      1. Computes each member's section properties (A, I, r) and material
%         properties (E, tensile/compressive strength) in the model's units.
%      2. Solves for member forces and support reactions using either
%           - the Method of Joints (statically determinate trusses only), or
%           - the Direct Stiffness Method (any stable truss, including
%             statically indeterminate ones; also gives joint displacements).
%      3. Finds the load factor (lambda) at which each member fails:
%           - tension members  -> material tensile strength
%           - compression      -> Euler or Johnson buckling (theoretical),
%                                 or an experimental fit P = A*L^alpha
%                                 (calibrated)
%      4. Reports the critical member(s), the loads at failure, member
%         deformations, and (stiffness only) joint displacements.
%      5. Draws the truss with forces, supports, loads and critical members.
%
%  HOW TO USE
%    Describe the structure in design() at the bottom of this file, set
%    model.solverMode and model.bucklingMode, then run the script.
%
%  CONVENTIONS
%    - Tension is positive, compression is negative.
%    - Degrees of freedom (DOFs) are ordered [x1..xJ, y1..yJ]:
%      joint j's x-direction is DOF j, its y-direction is DOF J + j.
%    - All results are in model.units (force, length). Material values in
%      design() are entered in psi and converted automatically.
%    - The analysis is linear: every force and displacement scales with the
%      applied loads, so the failure load = lambda x (applied loads).
%  ========================================================================

%% Load the model and basic sizes

model = design();
J = size(model.joints,1); % joints
M = size(model.members,1); % members

%% Adding Member Area, Inertia, Radius, and Properties
% Calculate before solving truss because the stiffness solver needs E and A
% Each member looks up its section and material by number, so many members can share one definition

member_Area = zeros(M,1);
member_Inertia = zeros(M,1);
member_Radius = zeros(M,1);
member_c = zeros(M,1);
for i = 1:length(model.memberSections)
    [member_Area(i), member_Inertia(i), member_Radius(i),member_c(i)] = sections(model.sections(model.memberSections(i)));
end

% Material properties converted from psi to the model's units
member_Elastic = zeros(M,1);
member_TStrength = zeros(M,1);
member_CStrength = zeros(M,1);
switch model.units(1)
    case "lbs"
        forceFactor = 1;
    case "oz"
        forceFactor = 16;     
    case "kip"
        forceFactor = 0.001;            
    case "N"
        forceFactor = 4.4482216;        
    case "kN"
        forceFactor = 0.0044482216;     
    otherwise
        error('Unknown unit entered, check for typo: %s', model.units(1))
end
switch model.units(2)
    case "in"
        lengthFactor = 1;
    case "ft"
        lengthFactor = 1 / 12;       
    case "m"
        lengthFactor = 0.0254;          
    case "km"
        lengthFactor = 0.0000254;    
    case "miles"
        lengthFactor = 1 / 63360;     
    otherwise
        error('Unknown unit entered, check for typo: %s', model.units(2))
end
    
stressFactor = forceFactor / (lengthFactor)^2; % stress factor = (force units per lbf) / (length units per in)^2
for i = 1:length(model.memberMaterials)
    prop = model.materials(model.memberMaterials(i)).properties;
    member_Elastic(i) = prop(1) * stressFactor;
    member_TStrength(i) = prop(2) * stressFactor;
    member_CStrength(i) = prop(3) * stressFactor;
end

%% Solve for Member Forces and Reactions
% Both solvers return the same outputs, so the rest of the script does not need to know which one ran
% Only the stiffness solver gives displacements

r = 0;
for i = 1:size(model.supports,1)
    if model.supports(i,2) == 1
        r = r + 1;
    end
    if model.supports(i,3) == 1
        r = r + 1;
    end
end

if all(model.memberType == 1)
    if (M + r > 2*J) && (model.solverMode == "joints") 
        error('This structure is statically indeterminate and cannot be solved using the joint method. Please use stiffness solver instead.');
    elseif (M + r < 2*J)
        error('This structure is unstable, and cannot be solved for.')
    end
elseif (any(model.memberType == 2)) && (model.solverMode == "joints")
    error('This structure cannot be solved using the joint solver because it contains frame members. Please use stiffness solver instead.'); 
end


switch model.solverMode
    case "joints"
        [member_forces, reactions, len, L] = solveJoints(model, J, M);
    case "stiffness"
        [member_forces, reactions, len, L, jointDisplacement, memberEndForces, xdiag, Vdiag, Mdiag, member_shear, vdiag, thetadiag, udiag, hasPartialDist] = solveStiffness(model, J, M, member_Elastic, member_Area, member_Inertia, model.memberType);
    otherwise
        error('Unknown solver mode entered, check for typo: %s', model.solverMode)
end

% Label each member as tension, compression, or zero-force
member_TC = strings(size(member_forces,1),1);
for i = 1:M % classifying the forces
    if member_forces(i) < 0
        TC = "Compression";
    elseif member_forces(i) > 0
        TC = "Tension";
    else
        TC = "Zero Force Member";
    end
    member_TC(i) = TC;
end

%% Member Failure Analysis (Tension Yield for Tensile Members, Euler & Johnson Buckling for Compressive Members)
% For every member, find the load factor lambda_m: how many times the whole
% load pattern can be scaled before that member fails.
%   Tension      : lambda = (tensile strength * A) / force
%   Compression  : lambda = Pcr / |force|, where Pcr comes from
%                  - Euler     Pcr = pi^2 E I / (K L)^2      (slender members)
%                  - Johnson   Pcr = A*sy*(1 - sy*(KL/r)^2 / (4 pi^2 E))
%                              (stocky members, KL/r below the transition)
%                  - Calibrated fit  Pcr = coeff * L^alpha  (from test data)
%   Zero-force   : cannot fail, lambda = inf
% The truss fails at the smallest lambda

Pcr = zeros(M,1);
member_K = zeros(M,1);
loadfactor = zeros(M,1);
isBeamColumn = false(M,1);
maxMoment = zeros(M,1);
maxShear = zeros(M,1);
sigmaMaxT = zeros(M,1);
sigmaMaxC = zeros(M,1);
bucklingLF = inf(M,1);
SR = zeros(M,1); % effective slender ratio
SRcr = zeros(M,1); % critical sldender ratio
failureMode = strings(M,1); % tracks whether Zero-Force, Tensile, Euler, or Johnson formula was used

% Calibrated mode: the fit only applies in the units it was measured in

if model.bucklingMode == "calibrated"
    if ~isequal(model.units, model.calibrationUnits)
        error('Calibrated fit requires units [%s, %s], but model.units is [%s, %s].', ...
            model.calibrationUnits(1), model.calibrationUnits(2), model.units(1), model.units(2));
    end
    coeff = model.calibration(1);
    alpha = model.calibration(2);
end

for m = 1:M
  member_K(m) = model.memberK(m);
  Pcr(m) = (pi^2) * member_Elastic(m) * member_Inertia(m) / ( member_K(m) * len(m) )^2; % euler buckling load formula for critical load
  SR(m) = member_K(m) * len(m) / member_Radius(m);
  SRcr(m) = sqrt( 2 * pi^2 * member_Elastic(m) / member_CStrength(m));

  if model.memberType(m) == 1
     % Truss member: 
      if member_forces(m) > 0 % tension members cannot fail through buckle, so they fail when the member stress > member material TS
        Pcr(m) = NaN;
        loadfactor(m) = (member_TStrength(m) * member_Area(m)) / member_forces(m); 
        failureMode(m) = "Tensile";
    
      elseif member_forces(m) < 0 % only takes members in compression, since only compression members can buckle
        switch model.bucklingMode 
            case "theoretical"
                if SR(m) < SRcr(m) % if the critical slender ratio is bigger, use the johnson formula for short compression members for more accuracy
                    Pcr(m) = member_Area(m) * (member_CStrength(m) * ( 1 - ((member_CStrength(m) * SR(m)^2) / (4 * pi^2 * member_Elastic(m)))));
                    failureMode(m) = "Johnson Formula";
                else
                    failureMode(m) = "Euler Formula";
                end    
            case "calibrated"
                Pcr(m) = coeff * len(m)^alpha;
                failureMode(m) = "Calibrated Fit";
            otherwise
                error('Unknown buckling mode entered, check for typo: %s', model.bucklingMode)
        end
        loadfactor(m) = Pcr(m) / abs(member_forces(m));
      else % for zero force members
        loadfactor(m) = inf; 
        failureMode(m) = "Zero-Force"; 
      end
  else
      % Frame member: combined axial + bending stress
        M_max = max(abs(Mdiag{m}));
        maxMoment(m) = M_max;
        maxShear(m) = max(abs(Vdiag{m}));

        sig_axial = member_forces(m) / member_Area(m);
        sig_bend  = (M_max * member_c(m)) / member_Inertia(m);

        sig_t = sig_axial + sig_bend;          % max tensile fiber stress
        sig_c = max(0, -(sig_axial - sig_bend)); % max compressive fiber stress magnitude

        sigmaMaxT(m) = max(0, sig_t);
        sigmaMaxC(m) = sig_c;

        lf_t = inf;
        if sig_t > 1e-12
            lf_t = member_TStrength(m) / sig_t;
        end

        lf_c = inf;
        if sig_c > 1e-12
            lf_c = member_CStrength(m) / sig_c;
        end

        lf_buck = inf;
        if member_forces(m) < -1e-12
            switch model.bucklingMode
                case "theoretical"
                    if SR(m) < SRcr(m)
                        Pcr(m) = member_Area(m) * (member_CStrength(m) * (1 - ((member_CStrength(m) * SR(m)^2) / (4 * pi^2 * member_Elastic(m)))));
                    end
                case "calibrated"
                    Pcr(m) = coeff * len(m)^alpha;
            end
            lf_buck = Pcr(m) / abs(member_forces(m));
            bucklingLF(m) = lf_buck;
        else
            Pcr(m) = NaN;
        end

        [loadfactor(m), idx_gov] = min([lf_t, lf_c, lf_buck]);
        if ~isfinite(loadfactor(m))
            failureMode(m) = "Zero-Force";
        elseif idx_gov == 1
            failureMode(m) = "Combined Stress (Tension)";
        elseif idx_gov == 2
            failureMode(m) = "Combined Stress (Compression)";
        else
            failureMode(m) = "Axial Buckling";
        end
        if (member_forces(m) < -1e-12) && (M_max > 1e-12)
            isBeamColumn(m) = true;
        end
   end
end


% Truss failure: the smallest load factor governs
lambda = min(loadfactor);
failureLoads = lambda * L;
critical_members = find(loadfactor <= lambda * 1.05); % critical members are members that have load factors within 5% from the minimum load factor

%% Printing Everything
% Header, per-member details, joint displacements (stiffness only), support reactions, and the critical failure summary

f_unit = model.units(1); % Force unit (e.g., "oz")
l_unit = model.units(2); % Length unit (e.g., "in")
stress_unit = sprintf('%s/%s^2', f_unit, l_unit); % Stress unit (e.g., "oz/in^2")
moment_unit = sprintf('%s ⋅ %s', f_unit, l_unit);


% Format top header descriptors
if model.solverMode == "stiffness"
    solver_str = "Direct stiffness method";
else
    solver_str = "Method of joints";
end

if model.bucklingMode == "calibrated"
    buckling_str = sprintf('Calibrated fit (P = %g L^%g)', model.calibration(1), model.calibration(2));
else
    buckling_str = "Theoretical";
end

fprintf('====================================================================\n');
fprintf('                      MEMBER ANALYSIS SUMMARY                       \n');
fprintf('====================================================================\n');
fprintf('Solver        : %s\n', solver_str);
fprintf('Buckling mode : %s\n', buckling_str);
fprintf('Units         : %s, %s\n', f_unit, l_unit);
fprintf('====================================================================\n');

for m = 1:M
    mat_idx = model.memberMaterials(m);
    sec_idx = model.memberSections(m);
    mat_name = model.materials(mat_idx).name;
    sec_shape = model.sections(sec_idx).shape;
    
    j1 = model.members(m,1);
    j2 = model.members(m,2);
    
    fprintf('Member %d (Joints %d -> %d):\n', m, j1, j2);
    fprintf('  Material & Section : %s | %s\n', mat_name, sec_shape);
    
    if model.bucklingMode == "calibrated"
        K_str = "N/A (in fit)";
    else
        K_str = sprintf('%.2f', member_K(m));
    end
    fprintf('  Geometry           : Length of Member = %.3f %s | Effective Length Factor K = %s\n', ...
        len(m), l_unit, K_str);
    fprintf('  Cross-Section      : Area = %.4f %s^2 | Inertia = %.5e %s^4 | Radius of Gyration = %.4f %s\n', ...
        member_Area(m), l_unit, member_Inertia(m), l_unit, member_Radius(m), l_unit);
    fprintf('  Material Props     : Elastic Modulus = %.3e %s | Tensile Strength = %.2f %s | Compressive Strength = %.2f %s\n', ...
        member_Elastic(m), stress_unit, member_TStrength(m), stress_unit, member_CStrength(m), stress_unit);
    fprintf('  Internal Force     : %.3f %s (%s)\n', abs(member_forces(m)), f_unit, member_TC(m));
    if model.memberType(m) == 2 && strcmp(model.solverMode, "stiffness")
        fprintf('  Shear & Moment     : Max Shear = %.3f %s (at x = 0: %.3f %s, at x = L: %.3f %s) | Max Moment = %.3f %s\n', ...
            maxShear(m), f_unit, member_shear(m,1), f_unit, member_shear(m,2), f_unit, maxMoment(m), moment_unit);

        [vmax, idx_v] = max(abs(vdiag{m}));
        [thmax, idx_th] = max(abs(thetadiag{m}));
        if ~hasPartialDist(m)
            xi = xdiag{m} / len(m);
            p_xi = polyfit(xi, vdiag{m}, 5);
            deg = numel(p_xi) - 1;
            pv = zeros(size(p_xi));
            for k = 1:numel(p_xi)
                pwr = deg - k + 1;
                pv(k) = p_xi(k) / (len(m)^pwr);
            end
            pth = polyder(pv);
            v_eq = formatPolyStr(pv, 'v(x)', len(m));
            th_eq = formatPolyStr(pth, 'theta(x)', len(m));
            fprintf('  Deflection (y'')    : |v|max = %.3e %s (@ x = %.3f %s) | |theta|max = %.3e rad (@ x = %.3f %s) | %s | %s\n', ...
                vmax, l_unit, xdiag{m}(idx_v), l_unit, thmax, xdiag{m}(idx_th), l_unit, v_eq, th_eq);
        else
            fprintf('  Deflection (y'')    : |v|max = %.3e %s (@ x = %.3f %s) | |theta|max = %.3e rad (@ x = %.3f %s)\n', ...
                vmax, l_unit, xdiag{m}(idx_v), l_unit, thmax, xdiag{m}(idx_th), l_unit);
        end
    end
    
    % Axial deformation from Hooke's law: delta = N*L/(E*A)
    % (works for both solvers; positive = longer, negative = shorter)
    elongation = (member_forces(m) * len(m)) / (member_Elastic(m) * member_Area(m));
    strain = elongation / len(m);
    if elongation > 1e-12
        def_type = "stretching";
    elseif elongation < -1e-12
        def_type = "shortening";
    else
        def_type = "none";
    end
    fprintf('  Deformation        : Elongation = %+.2e %s (%s) | Strain = %+.2e\n', ...
        elongation, l_unit, def_type, strain);
    
    switch failureMode(m)
        case "Tensile"
            tensile_cap = member_TStrength(m) * member_Area(m);
            fprintf('  Failure Analysis   : Mode = Tensile | Tensile Capacity = %.3f %s | Load Factor = %.3f\n', ...
                tensile_cap, f_unit, loadfactor(m));
        case {"Euler Formula", "Johnson Formula"}
            fprintf('  Failure Analysis   : Mode = %s | Pcr = %.3f %s | SR = %.2f, SRcr = %.2f | Load Factor = %.3f\n', ...
                failureMode(m), Pcr(m), f_unit, SR(m), SRcr(m), loadfactor(m));
        case "Calibrated Fit"
            fprintf('  Failure Analysis   : Mode = Calibrated Fit | Pcr = %.3f %s | Load Factor = %.3f\n', ...
                Pcr(m), f_unit, loadfactor(m));
        case "Zero-Force"
            fprintf('  Failure Analysis   : Mode = Zero-Force | N/A\n');
        case {"Combined Stress (Tension)", "Combined Stress (Compression)", "Axial Buckling"}
            if member_forces(m) < -1e-12
                if strcmp(model.bucklingMode, "calibrated")
                    buck_str = sprintf('Pcr = %.3f %s | buckling LF = %.3f', ...
                        Pcr(m), f_unit, bucklingLF(m));
                else
                    buck_str = sprintf('Pcr = %.3f %s | SR = %.2f, SRcr = %.2f | buckling LF = %.3f', ...
                        Pcr(m), f_unit, SR(m), SRcr(m), bucklingLF(m));
                end
            else
                buck_str = 'Buckling: N/A (no compression)';
            end
            fprintf('  Failure Analysis   : Mode = %s | Max Tensile Stress = %.3e %s, Max Compressive Stress = %.3e %s | Load Factor = %.3f | %s\n', ...
                failureMode(m), sigmaMaxT(m), stress_unit, sigmaMaxC(m), stress_unit, loadfactor(m), buck_str);
    end
    if isBeamColumn(m)
        fprintf('  Note               : Compressed member with bending — beam-column interaction check needed (full design-code check is beyond this program).\n');
    end
    fprintf('--------------------------------------------------------------------\n');
end

% Joint displacements (stiffness solver only), at the applied load
% Directions held by a support are shown as fixed
if model.solverMode == "stiffness"
    fprintf('\n====================================================================\n');
    fprintf('JOINT DISPLACEMENTS (at applied load)\n');
    fprintf('====================================================================\n');
    
    % Identify fixed x and y joints from model.supports
    fixed_x = model.supports(model.supports(:,2) == 1, 1);
    fixed_y = model.supports(model.supports(:,3) == 1, 1);
    
    u_mag = zeros(J, 1);
    for j = 1:J
        ux = jointDisplacement(j);
        uy = jointDisplacement(J + j);
        u_mag(j) = sqrt(ux^2 + uy^2);
        
        if ismember(j, fixed_x)
            ux_str = sprintf('%-15s', ' 0 (fixed)');
        else
            ux_str = sprintf('%+10.3e %-4s', ux, l_unit);
        end
        
        if ismember(j, fixed_y)
            uy_str = sprintf('%-15s', ' 0 (fixed)');
        else
            uy_str = sprintf('%+10.3e %-4s', uy, l_unit);
        end
        
        fprintf('  Joint %d : ux = %s  uy = %s  |u| = %.2e %s\n', ...
            j, ux_str, uy_str, u_mag(j), l_unit);
    end
    
    [max_disp, max_joint] = max(u_mag);
    fprintf('  Max displacement: Joint %d, %.2e %s\n', max_joint, max_disp, l_unit);
end

% Support reactions, in the same order the supports are listed
fprintf('\n====================================================================\n');
fprintf('                         SUPPORT REACTIONS                          \n');
fprintf('====================================================================\n');
C = 1;
sum_Rx = 0;
sum_Ry = 0;
for r = 1:size(model.supports, 1)
    j = model.supports(r, 1);
    if isfield(model, 'supportNames') && numel(model.supportNames) >= r && strlength(model.supportNames(r)) > 0
        sup_type = regexprep(char(model.supportNames(r)), '(^|\s)\S', '${upper($0)}');
    elseif model.supports(r, 2) == 1 && model.supports(r, 3) == 1
        sup_type = 'Pin';
    else
        sup_type = 'Roller';
    end

    if model.supports(r, 2) == 1
        fprintf('  Joint %d (%s): Rx = %.3f %s\n', j, sup_type, reactions(C), f_unit);
        sum_Rx = sum_Rx + reactions(C);
        C = C + 1;
    end
    if model.supports(r, 3) == 1
        fprintf('  Joint %d (%s): Ry = %.3f %s\n', j, sup_type, reactions(C), f_unit);
        sum_Ry = sum_Ry + reactions(C);
        C = C + 1;
    end
    if size(model.supports, 2) >= 4 && model.supports(r, 4) == 1
        fprintf('  Joint %d (%s): Mz = %.3f %s\n', j, sup_type, reactions(C), moment_unit);
        C = C + 1;
    end
end

% Global equilibrium check: sum(reactions) + sum(loads) ≈ 0 in x and y
total_Lx = sum(L(1:J));
total_Ly = sum(L(J+1:2*J));
eq_x = sum_Rx + total_Lx;
eq_y = sum_Ry + total_Ly;
fprintf('  ------------------------------------------------------------------\n');
fprintf('  Equilibrium Check (Sum Reactions + Sum Loads):\n');
fprintf('    x-direction : %+.3e %s  (Rx_sum = %.3f, Fx_sum = %.3f)\n', eq_x, f_unit, sum_Rx, total_Lx);
fprintf('    y-direction : %+.3e %s  (Ry_sum = %.3f, Fy_sum = %.3f)\n', eq_y, f_unit, sum_Ry, total_Ly);

% Critical members and the loads at which the truss fails
fprintf('\n====================================================================\n');
fprintf('                     CRITICAL FAILURE SUMMARY                       \n');
fprintf('====================================================================\n');
if isfinite(lambda)
    fprintf('  Minimum Load Factor (lambda) : %.3f\n', lambda);
    fprintf('  Critical Members (within 5%% of lambda):\n');
    for k = 1:length(critical_members)
        cm = critical_members(k);
        fprintf('    Member %d -> Load Factor = %.3f | Failure Mode: %s\n', ...
            cm, loadfactor(cm), failureMode(cm));
    end
    fprintf('  Applied Loads at Failure:\n');
    hasAnyLoadPrinted = false;
    if isfield(model, 'loads') && ~isempty(model.loads)
        for r = 1:size(model.loads, 1)
            j  = model.loads(r, 1);
            Fx = model.loads(r, 2);
            Fy = model.loads(r, 3);
            if size(model.loads, 2) >= 4
                Mz = model.loads(r, 4);
            else
                Mz = 0;
            end
            if Fx ~= 0 || Fy ~= 0 || Mz ~= 0
                hasAnyLoadPrinted = true;
                if Mz ~= 0
                    fprintf('    Joint %d -> Fx = %.3f %s, Fy = %.3f %s, Mz = %.3f %s\n', ...
                        j, lambda*Fx, f_unit, lambda*Fy, f_unit, lambda*Mz, moment_unit);
                else
                    fprintf('    Joint %d -> Fx = %.3f %s, Fy = %.3f %s\n', ...
                        j, lambda*Fx, f_unit, lambda*Fy, f_unit);
                end
            end
        end
    end
    if isfield(model, 'distributedLoads') && ~isempty(model.distributedLoads)
        dist_unit = sprintf('%s/%s', f_unit, l_unit);
        for idx = 1:size(model.distributedLoads, 1)
            m  = model.distributedLoads(idx, 1);
            w1 = model.distributedLoads(idx, 2);
            w2 = model.distributedLoads(idx, 3);
            if w1 ~= 0 || w2 ~= 0
                hasAnyLoadPrinted = true;
                fprintf('    Member %d (dist. load row %d) -> w1 = %.3f %s, w2 = %.3f %s\n', ...
                    m, idx, lambda*w1, dist_unit, lambda*w2, dist_unit);
            end
        end
    end
    if ~hasAnyLoadPrinted
        fprintf('    None (zero applied loads).\n');
    end
else
    fprintf('  No members carry load (all zero-force members).\n');
end
fprintf('====================================================================\n');

%% Creating Truss/Beam Diagram
% Figure 1: the structure, colored by tension/compression, with critical members highlighted, every support (pin, roller, wall roller, fixed), point loads, distributed loads and their resultants.
% Figure 2: shear and moment diagrams drawn along every frame member.
% Figure 3: V(x) and M(x) plots for the critical frame members.
% Figures 4-5: deformed shape and deflection/slope plots (see the Deformed Shape section below).

figure('Color', 'w', 'Name', 'Truss/Beam Diagram');
hold on; axis equal; box on;

Xd = model.joints(:,1).';   % joint x coordinates (row vector)
Yd = model.joints(:,2).';   % joint y coordinates (row vector)

% Scale for symbols, based on overall structure size
span     = max([max(Xd) - min(Xd), max(Yd) - min(Yd), 1e-9]);
s        = 0.035 * span;      % support symbol size
arrowLen = 0.20 * span;       % point-load arrow length
xMid     = mean(Xd);          % used to decide which side side-supports go on

colT    = [0.00 0.45 0.74];   % tension (blue)
colC    = [0.85 0.33 0.10];   % compression (orange)
colZ    = [0.50 0.50 0.50];   % zero-force (gray)
colCrit = [0.80 0.00 0.00];   % critical member (red)
colLoad = [0.47 0.20 0.65];   % loads (purple)
colRes  = [0.25 0.10 0.40];   % resultant of a distributed load (dark purple)
colSup  = [0.75 0.75 0.75];   % support fill (light gray)
tolF = 1e-9 * max(1, max(abs(L)));   % forces smaller than this count as zero

hasCrit = isfinite(lambda) && ~isempty(critical_members);

% Member direction cosines (needed for distributed loads and diagrams)
cD = zeros(M,1);  sD = zeros(M,1);
for m = 1:M
    j1 = model.members(m,1);  j2 = model.members(m,2);
    cD(m) = (Xd(j2) - Xd(j1)) / len(m);
    sD(m) = (Yd(j2) - Yd(j1)) / len(m);
end

% Arrowhead helper: tip (xt,yt), unit direction (ux,uy), head length hl, head width hw
headXY = @(xt, yt, ux, uy, hl, hw) deal( ...
    [xt, xt - ux*hl - uy*hw/2, xt - ux*hl + uy*hw/2], ...
    [yt, yt - uy*hl + ux*hw/2, yt - uy*hl - ux*hw/2]);

% --- Members ---
for m = 1:M
    j1 = model.members(m,1);
    j2 = model.members(m,2);
    if member_forces(m) > tolF
        col = colT;
    elseif member_forces(m) < -tolF
        col = colC;
    else
        col = colZ;
    end
    plot([Xd(j1) Xd(j2)], [Yd(j1) Yd(j2)], '-', 'Color', col, 'LineWidth', 2);
end

% --- Critical members (drawn on top, thicker) ---
if hasCrit
    for m = critical_members(:).'
        j1 = model.members(m,1);
        j2 = model.members(m,2);
        plot([Xd(j1) Xd(j2)], [Yd(j1) Yd(j2)], '-', 'Color', colCrit, 'LineWidth', 5);
    end
end

% --- Member labels at midpoints ---
for m = 1:M
    j1 = model.members(m,1);
    j2 = model.members(m,2);
    xm = (Xd(j1) + Xd(j2)) / 2;
    ym = (Yd(j1) + Yd(j2)) / 2;
    lbl = sprintf('m%d', m);
    if hasCrit && any(critical_members == m)
        text(xm, ym, lbl, 'Color', colCrit, 'FontWeight', 'bold', ...
            'BackgroundColor', 'w', 'HorizontalAlignment', 'center', 'FontSize', 9);
    else
        text(xm, ym, lbl, 'BackgroundColor', 'w', ...
            'HorizontalAlignment', 'center', 'FontSize', 8);
    end
end

% --- Supports ---
% Symbols are drawn in a local frame where "down" (g) points into the ground or wall,
% then rotated so the ground sits under (or beside) the joint.
supLabelX = [];  supLabelY = [];
for r = 1:size(model.supports,1)
    j    = model.supports(r,1);
    fixX = model.supports(r,2);
    fixY = model.supports(r,3);
    fixR = size(model.supports,2) >= 4 && model.supports(r,4) == 1;
    xs = Xd(j);  ys = Yd(j);

    if fixR
        kind = 'Fixed';
        % wall goes on the side away from the members attached to this joint
        away = [0 0];
        for m = 1:M
            if model.members(m,1) == j
                away = away - [cD(m) sD(m)];
            elseif model.members(m,2) == j
                away = away + [cD(m) sD(m)];
            end
        end
        if norm(away) < 1e-9
            g = [0 -1];
        else
            g = away / norm(away);
        end
    elseif fixX && fixY
        kind = 'Pin';
        g = [0 -1];                 % ground below the joint
    elseif fixY
        kind = 'Roller';
        g = [0 -1];                 % rolls horizontally, ground below
    elseif fixX
        kind = 'Roller';
        if xs <= xMid               % rolls vertically, wall on the outer side
            g = [-1 0];
        else
            g = [1 0];
        end
    else
        continue                    % row with no restraint: nothing to draw
    end
    p = [-g(2) g(1)];               % direction along the ground

    % helper: local coordinates (along ground a, toward ground b) -> global
    toXY = @(a, b) deal(xs + a*p(1) + b*g(1), ys + a*p(2) + b*g(2));

    switch kind
        case 'Fixed'
            % solid wall through the joint with heavy hatching behind it
            depth = 0;
            [wx, wy] = toXY([-2.2*s, 2.2*s], [0, 0]);
            plot(wx, wy, 'k-', 'LineWidth', 3);
            for k = -2.0:0.5:2.0
                [hx, hy] = toXY([k*s, (k-0.6)*s], [0, 0.9*s]);
                plot(hx, hy, 'k-');
            end
            [lx, ly] = toXY(0, 2.0*s);
        case 'Pin'
            [tx, ty] = toXY([-s, s, 0], [1.6*s, 1.6*s, 0]);
            fill(tx, ty, colSup, 'EdgeColor', 'k');
            depth = 1.6*s;
        otherwise % roller
            [tx, ty] = toXY([-s, s, 0], [1.2*s, 1.2*s, 0]);
            fill(tx, ty, colSup, 'EdgeColor', 'k');
            rw = 0.25*s;                                    % wheel radius
            for a = [-0.5*s, 0.5*s]
                [cx, cy] = toXY(a, 1.2*s + rw);
                th = linspace(0, 2*pi, 30);
                fill(cx + rw*cos(th), cy + rw*sin(th), 'w', 'EdgeColor', 'k');
            end
            depth = 1.2*s + 2*rw;
    end

    if ~strcmp(kind, 'Fixed')
        % ground line + hatching
        [gx, gy] = toXY([-1.6*s, 1.6*s], [depth, depth]);
        plot(gx, gy, 'k-', 'LineWidth', 1.5);
        for k = -1.4:0.7:1.4
            [hx, hy] = toXY([k*s, (k-0.5)*s], [depth, depth + 0.6*s]);
            plot(hx, hy, 'k-');
        end
        [lx, ly] = toXY(0, depth + 1.4*s);
    end

    % label beyond the hatching
    if g(1) > 0.5
        halign = 'left';
    elseif g(1) < -0.5
        halign = 'right';
    else
        halign = 'center';
    end
    text(lx, ly, kind, 'HorizontalAlignment', halign, 'FontSize', 8);
    supLabelX(end+1) = lx;
    supLabelY(end+1) = ly;
end

% --- Applied point loads (arrow starts at the loaded joint, points along the load) ---
loadTipX = [];  loadTipY = [];
for r = 1:size(model.loads,1)
    j  = model.loads(r,1);
    Fx = model.loads(r,2);
    Fy = model.loads(r,3);
    Fmag = hypot(Fx, Fy);
    if Fmag == 0
        continue
    end
    u  = [Fx, Fy] / Fmag;                         % load direction
    xt = Xd(j) + u(1)*arrowLen;                   % arrow tip
    yt = Yd(j) + u(2)*arrowLen;
    headL = 0.25*arrowLen;  headW = 0.12*arrowLen;
    plot([Xd(j) xt - u(1)*headL], [Yd(j) yt - u(2)*headL], '-', 'Color', colLoad, 'LineWidth', 2.5);
    [hx, hy] = headXY(xt, yt, u(1), u(2), headL, headW);
    fill(hx, hy, colLoad, 'EdgeColor', colLoad);
    if hasCrit
        lbl = sprintf('%.1f %s (fails at %.1f)', Fmag, f_unit, lambda*Fmag);
    else
        lbl = sprintf('%.1f %s', Fmag, f_unit);
    end
    text(xt + 0.6*s, yt, lbl, 'Color', colLoad, 'FontWeight', 'bold', 'FontSize', 9);
    loadTipX(end+1) = xt;
    loadTipY(end+1) = yt;
end

% --- Distributed loads: arrows along the member + resultant at its centroid ---
distRows = zeros(0,6);
if isfield(model, 'distributedLoads') && ~isempty(model.distributedLoads)
    distRows = model.distributedLoads;
end
if ~isempty(distRows)
    wMax = max(max(abs(distRows(:,2:3))));
    if wMax > 0
        wScale = 0.6 * arrowLen / wMax;           % arrow length per unit of w
    else
        wScale = 0;
    end
    for idx = 1:size(distRows,1)
        m  = distRows(idx,1);
        w1 = distRows(idx,2);  w2 = distRows(idx,3);
        xa = distRows(idx,4);  xb = distRows(idx,5);
        if size(distRows,2) >= 6
            dir_flag = distRows(idx,6);
        else
            dir_flag = 2;
        end
        if m < 1 || m > M || (w1 == 0 && w2 == 0)
            continue
        end
        d = len(m);
        if xb <= xa
            xa = 0;  xb = d;                      % convention: x_end <= x_start means full span
        else
            xa = max(0, xa);  xb = min(d, xb);
        end
        if dir_flag == 1
            dvec = [-sD(m), cD(m)];               % perpendicular to the member (local y')
        else
            dvec = [0, 1];                        % global y
        end
        j1 = model.members(m,1);
        wFun = @(x) w1 + (w2 - w1) * (x - xa) / (xb - xa);

        nArr = max(3, round(10 * (xb - xa) / max(len)));
        xs_arr = linspace(xa, xb, nArr);
        tailX = zeros(1,nArr);  tailY = zeros(1,nArr);
        for k = 1:nArr
            wk = wFun(xs_arr(k));
            Px = Xd(j1) + xs_arr(k)*cD(m);
            Py = Yd(j1) + xs_arr(k)*sD(m);
            if abs(wk) < 1e-12 * wMax
                tailX(k) = Px;  tailY(k) = Py;
                continue
            end
            u  = dvec * sign(wk);                 % direction the load pushes
            hlen = wScale * abs(wk);
            tailX(k) = Px - u(1)*hlen;
            tailY(k) = Py - u(2)*hlen;
            headL = min(0.35*hlen, 0.06*arrowLen);  headW = 0.6*headL;
            plot([tailX(k), Px - u(1)*headL], [tailY(k), Py - u(2)*headL], '-', 'Color', colLoad, 'LineWidth', 1);
            [hx, hy] = headXY(Px, Py, u(1), u(2), headL, headW);
            fill(hx, hy, colLoad, 'EdgeColor', colLoad);
        end
        plot(tailX, tailY, '-', 'Color', colLoad, 'LineWidth', 1.2);   % line joining the tails
        text(tailX(1), tailY(1), sprintf(' %g', abs(w1)), 'Color', colLoad, 'FontSize', 7, ...
            'VerticalAlignment', 'bottom');
        if w2 ~= w1
            text(tailX(end), tailY(end), sprintf(' %g', abs(w2)), 'Color', colLoad, 'FontSize', 7, ...
                'VerticalAlignment', 'bottom');
        end
        loadTipX = [loadTipX, tailX];  loadTipY = [loadTipY, tailY]; %#ok<AGROW>

        % resultant: area under the load, acting at the centroid of the trapezoid
        Rmag = 0.5 * (w1 + w2) * (xb - xa);
        if abs(w1 + w2) > 1e-12 * wMax
            xbar = xa + (xb - xa) * (w1 + 2*w2) / (3 * (w1 + w2));
            Px = Xd(j1) + xbar*cD(m);
            Py = Yd(j1) + xbar*sD(m);
            u  = dvec * sign(Rmag);
            hlen = 1.5 * wScale * max(abs([w1 w2]));
            tX = Px - u(1)*hlen;  tY = Py - u(2)*hlen;
            headL = 0.12*arrowLen;  headW = 0.08*arrowLen;
            plot([tX, Px - u(1)*headL], [tY, Py - u(2)*headL], '--', 'Color', colRes, 'LineWidth', 2);
            [hx, hy] = headXY(Px, Py, u(1), u(2), headL, headW);
            fill(hx, hy, colRes, 'EdgeColor', colRes);
            rl = {sprintf('R = %.4g %s', abs(Rmag), f_unit), ...
                  sprintf('x = %.3g %s (m%d)', xbar, l_unit, m)};
            text(tX, tY, rl, 'Color', colRes, 'FontWeight', 'bold', 'FontSize', 8, ...
                'HorizontalAlignment', 'center', 'VerticalAlignment', 'bottom');
            loadTipX(end+1) = tX;  loadTipY(end+1) = tY;
        end
    end
end

% --- Joints ---
plot(Xd, Yd, 'ko', 'MarkerFaceColor', 'w', 'MarkerSize', 7, 'LineWidth', 1.2);
for j = 1:J
    text(Xd(j) - 0.9*s, Yd(j) + 0.9*s, sprintf('J%d', j), ...
        'FontSize', 8, 'Color', 'k', 'HorizontalAlignment', 'right');
end

% --- Legend (dummy handles so every entry always shows) ---
h = gobjects(4,1);
h(1) = plot(NaN, NaN, '-', 'Color', colT,    'LineWidth', 2);
h(2) = plot(NaN, NaN, '-', 'Color', colC,    'LineWidth', 2);
h(3) = plot(NaN, NaN, '-', 'Color', colZ,    'LineWidth', 2);
h(4) = plot(NaN, NaN, '-', 'Color', colCrit, 'LineWidth', 5);
if hasCrit
    critLbl = ['Critical: ', strjoin(arrayfun(@(m) sprintf('m%d', m), ...
        critical_members(:).', 'UniformOutput', false), ', ')];
else
    critLbl = 'Critical: none';
end
legend(h, {'Tension', 'Compression', 'Zero axial force', critLbl}, ...
    'Location', 'northeastoutside');

% --- Axes / title ---
pad  = 0.15 * span;
xAll = [Xd, loadTipX, supLabelX];
yAll = [Yd, loadTipY, supLabelY];
xlim([min(xAll) - pad, max(xAll) + pad]);
ylim([min(yAll) - pad, max(yAll) + pad]);
xlabel(sprintf('x (%s)', l_unit));
ylabel(sprintf('y (%s)', l_unit));
if hasCrit
    title(sprintf('Load factor \\lambda = %.3f  |  critical: %s', lambda, ...
        strjoin(arrayfun(@(m) sprintf('m%d', m), critical_members(:).', ...
        'UniformOutput', false), ', ')));
else
    title('No member reaches failure under this load pattern');
end
grid on;
hold off;

%% Shear and Moment Diagrams (frame members, stiffness solver only)
% Figure 2 draws V and M along EVERY frame member, offset perpendicular to the member
% (positive values on the member's +y' side), so the whole structure can be read at once.
% Figure 3 plots V(x) and M(x) for the critical frame members, with the maxima marked.

frameMembers = find(model.memberType(:) == 2).';
if strcmp(model.solverMode, "stiffness") && ~isempty(frameMembers)

    Vmax_m = zeros(M,1);  Mmax_m = zeros(M,1);
    for m = frameMembers
        Vmax_m(m) = max(abs(Vdiag{m}));
        Mmax_m(m) = max(abs(Mdiag{m}));
    end

    colPos = [0.20 0.55 0.85];   % positive values
    colNeg = [0.90 0.35 0.30];   % negative values

    figure('Color', 'w', 'Name', 'Shear and Moment Diagrams', 'Position', [100 100 900 750]);
    names = {'Shear V', 'Moment M (positive = sagging)'};
    units = {f_unit, moment_unit};
    for pIdx = 1:2
        subplot(2, 1, pIdx);  hold on;  axis equal;  box on;  grid on;
        if pIdx == 1, vals = Vdiag; else, vals = Mdiag; end
        if pIdx == 1, vmax = max(Vmax_m); else, vmax = max(Mmax_m); end
        if vmax > 0
            dScale = 0.15 * span / vmax;
        else
            dScale = 0;
        end
        % structure in light gray
        for m = 1:M
            j1 = model.members(m,1);  j2 = model.members(m,2);
            plot([Xd(j1) Xd(j2)], [Yd(j1) Yd(j2)], '-', 'Color', [0.7 0.7 0.7], 'LineWidth', 1.5);
        end
        for m = frameMembers
            j1 = model.members(m,1);
            x  = xdiag{m};  v = vals{m};
            n  = [-sD(m), cD(m)];                              % member's +y' direction
            Px = Xd(j1) + x*cD(m);  Py = Yd(j1) + x*sD(m);     % points on the member
            vp = max(v, 0);  vn = min(v, 0);
            fill([Px, fliplr(Px + vp*dScale*n(1))], [Py, fliplr(Py + vp*dScale*n(2))], ...
                colPos, 'EdgeColor', 'none', 'FaceAlpha', 0.6);
            fill([Px, fliplr(Px + vn*dScale*n(1))], [Py, fliplr(Py + vn*dScale*n(2))], ...
                colNeg, 'EdgeColor', 'none', 'FaceAlpha', 0.6);
            plot(Px + v*dScale*n(1), Py + v*dScale*n(2), 'k-', 'LineWidth', 1);
            % label the largest value on this member
            [~, k] = max(abs(v));
            isCritM = hasCrit && any(critical_members == m);
            if isCritM, tc = colCrit; fw = 'bold'; else, tc = 'k'; fw = 'normal'; end
            text(Px(k) + v(k)*dScale*n(1), Py(k) + v(k)*dScale*n(2), ...
                sprintf(' m%d: %.3g', m, v(k)), 'Color', tc, 'FontWeight', fw, 'FontSize', 8);
        end
        plot(Xd, Yd, 'ko', 'MarkerFaceColor', 'w', 'MarkerSize', 5);
        xlim([min(Xd) - pad, max(Xd) + pad]);
        ylim([min(Yd) - 0.15*span - pad, max(Yd) + 0.15*span + pad]);
        title(sprintf('%s (%s), drawn on member +y'' side', names{pIdx}, units{pIdx}));
        xlabel(sprintf('x (%s)', l_unit));  ylabel(sprintf('y (%s)', l_unit));
        hold off;
    end

    % detail plots for the critical frame members (up to 4)
    if hasCrit
        critFrames = intersect(critical_members(:).', frameMembers);
    else
        critFrames = [];
    end
    critFrames = critFrames(1:min(4, numel(critFrames)));
    if ~isempty(critFrames)
        figure('Color', 'w', 'Name', 'Critical Member V and M');
        nC = numel(critFrames);
        for k = 1:nC
            m = critFrames(k);
            x = xdiag{m};
            [~, iV] = max(abs(Vdiag{m}));
            [~, iM] = max(abs(Mdiag{m}));

            subplot(nC, 2, 2*k - 1);  hold on;  grid on;
            area(x, Vdiag{m}, 'FaceColor', colPos, 'FaceAlpha', 0.4, 'EdgeColor', 'k');
            plot(x(iV), Vdiag{m}(iV), 'ro', 'MarkerFaceColor', 'r');
            text(x(iV), Vdiag{m}(iV), sprintf('  |V|max = %.3g %s @ x = %.3g', ...
                abs(Vdiag{m}(iV)), f_unit, x(iV)), 'FontSize', 8);
            title(sprintf('m%d shear', m));  xlabel(sprintf('x along member (%s)', l_unit));
            ylabel(sprintf('V (%s)', f_unit));  hold off;

            subplot(nC, 2, 2*k);  hold on;  grid on;
            area(x, Mdiag{m}, 'FaceColor', colNeg, 'FaceAlpha', 0.4, 'EdgeColor', 'k');
            plot(x(iM), Mdiag{m}(iM), 'ro', 'MarkerFaceColor', 'r');
            text(x(iM), Mdiag{m}(iM), sprintf('  |M|max = %.3g %s @ x = %.3g', ...
                abs(Mdiag{m}(iM)), moment_unit, x(iM)), 'FontSize', 8);
            title(sprintf('m%d moment (positive = sagging)', m));
            xlabel(sprintf('x along member (%s)', l_unit));
            ylabel(sprintf('M (%s)', moment_unit));  hold off;
        end
    end
end

%% Deformed Shape Diagrams (stiffness solver only)
% Figure 4: the deformed structure drawn over the original. Frame members follow
%           v(x) from the deflection integration (so the curve leaves each joint at
%           the joint's rotation); truss members stay straight between displaced joints.
%           Displacements are magnified so the largest one is about 10% of the span.
% Figure 5: v(x) and theta(x) along the critical frame members (up to 4).

if strcmp(model.solverMode, "stiffness")

    ux_j = jointDisplacement(1:J).';        % joint x displacements (row)
    uy_j = jointDisplacement(J+1:2*J).';    % joint y displacements (row)

    % Find the largest true displacement: at the joints, and inside frame members
    [dMax, jMax] = max(hypot(ux_j, uy_j));
    maxWhere = sprintf('joint %d', jMax);
    maxMem = 0;  maxIdx = 0;
    for m = 1:M
        if model.memberType(m) == 2 && ~isempty(vdiag{m})
            [dm, k] = max(hypot(udiag{m}, vdiag{m}));
            if dm > dMax * (1 + 1e-4)   % ignore tiny integration noise next to a joint
                dMax = dm;  maxMem = m;  maxIdx = k;
                maxWhere = sprintf('m%d, x = %.3g %s', m, xdiag{m}(k), l_unit);
            end
        end
    end

    defFrac = 0.05;                         % largest displacement drawn as defFrace * 100% of the span (change to taste)
    if dMax > 0
        defScale = defFrac * span / dMax;   % magnification factor
    else
        defScale = 0;
    end

    figure('Color', 'w', 'Name', 'Deformed Shape');
    hold on;  axis equal;  box on;  grid on;

    colDef = [0.00 0.45 0.74];   % deformed members (blue)
    hOrig = [];  hDef = [];  hCritD = [];

    for m = 1:M
        j1 = model.members(m,1);  j2 = model.members(m,2);

        % original position (gray, dashed)
        hOrig = plot([Xd(j1) Xd(j2)], [Yd(j1) Yd(j2)], '--', 'Color', [0.6 0.6 0.6], 'LineWidth', 1.2);

        if model.memberType(m) == 2 && ~isempty(vdiag{m})
            % frame member: P(x) = P1 + x*e + scale*(u(x)*e + v(x)*n)
            x = xdiag{m};
            e = [cD(m), sD(m)];   % local x' direction
            n = [-sD(m), cD(m)];  % local y' direction
            Px = Xd(j1) + x*e(1) + defScale*(udiag{m}*e(1) + vdiag{m}*n(1));
            Py = Yd(j1) + x*e(2) + defScale*(udiag{m}*e(2) + vdiag{m}*n(2));
        else
            % truss member: straight line between the displaced joints
            Px = [Xd(j1) + defScale*ux_j(j1), Xd(j2) + defScale*ux_j(j2)];
            Py = [Yd(j1) + defScale*uy_j(j1), Yd(j2) + defScale*uy_j(j2)];
        end

        if hasCrit && any(critical_members == m)
            hCritD = plot(Px, Py, '-', 'Color', colCrit, 'LineWidth', 2.5);
        else
            hDef = plot(Px, Py, '-', 'Color', colDef, 'LineWidth', 2);
        end
    end

    % displaced joints
    plot(Xd + defScale*ux_j, Yd + defScale*uy_j, 'ko', 'MarkerFaceColor', 'w', 'MarkerSize', 5);

    % supports at their original spots (square = fixed, triangle = pin/roller)
    for r = 1:size(model.supports, 1)
        j = model.supports(r, 1);
        if model.supports(r, 4) == 1, mk = 's'; else, mk = '^'; end
        plot(Xd(j), Yd(j), ['k' mk], 'MarkerFaceColor', [0.85 0.85 0.85], 'MarkerSize', 9);
    end

    % mark and label the true maximum displacement
    if dMax > 0
        if maxMem > 0
            m = maxMem;  j1 = model.members(m,1);  k = maxIdx;
            x = xdiag{m}(k);
            mx = Xd(j1) + x*cD(m) + defScale*(udiag{m}(k)*cD(m) - vdiag{m}(k)*sD(m));
            my = Yd(j1) + x*sD(m) + defScale*(udiag{m}(k)*sD(m) + vdiag{m}(k)*cD(m));
        else
            mx = Xd(jMax) + defScale*ux_j(jMax);
            my = Yd(jMax) + defScale*uy_j(jMax);
        end
        plot(mx, my, 'o', 'Color', colCrit, 'MarkerFaceColor', colCrit, 'MarkerSize', 7);
        if mx > xMid, hAl = 'right'; else, hAl = 'left'; end   % keep the label inside the axes
        text(mx, my, sprintf('max |\\delta| = %.3e %s (%s)  ', dMax, l_unit, maxWhere), ...
            'FontSize', 9, 'FontWeight', 'bold', 'VerticalAlignment', 'top', 'HorizontalAlignment', hAl);
    end

    % legend (only the handles that exist)
    hL = [hOrig, hDef, hCritD];
    lbl = {'Original'};
    if ~isempty(hDef),   lbl{end+1} = 'Deformed'; end
    if ~isempty(hCritD), lbl{end+1} = 'Deformed (critical)'; end
    legend(hL, lbl, 'Location', 'best');

    xlim([min(Xd) - pad, max(Xd) + pad]);
    ylim([min(Yd) - pad, max(Yd) + pad]);
    title(sprintf('Deformed shape at applied load (displacements \\times %.3g)', defScale));
    xlabel(sprintf('x (%s)', l_unit));  ylabel(sprintf('y (%s)', l_unit));
    hold off;

    % ---- Figure 5: v(x) and theta(x) for the critical frame members ----
    frameMembers = find(model.memberType(:) == 2).';
    if hasCrit
        critFrames = intersect(critical_members(:).', frameMembers);
    else
        critFrames = [];
    end
    critFrames = critFrames(1:min(4, numel(critFrames)));
    if ~isempty(critFrames)
        figure('Color', 'w', 'Name', 'Critical Member Deflection and Slope');
        nC = numel(critFrames);
        for k = 1:nC
            m = critFrames(k);
            x = xdiag{m};
            [~, iv] = max(abs(vdiag{m}));
            [~, it] = max(abs(thetadiag{m}));

            subplot(nC, 2, 2*k - 1);  hold on;  grid on;
            plot(x, vdiag{m}, '-', 'Color', colDef, 'LineWidth', 1.5);
            plot([x(1) x(end)], [0 0], 'k-');
            plot(x(iv), vdiag{m}(iv), 'ro', 'MarkerFaceColor', 'r');
            if x(iv) > x(end)/2, hAl = 'right'; else, hAl = 'left'; end
            text(x(iv), vdiag{m}(iv), sprintf('  |v|max = %.3e %s @ x = %.3g  ', ...
                abs(vdiag{m}(iv)), l_unit, x(iv)), 'FontSize', 8, 'HorizontalAlignment', hAl);
            title(sprintf('m%d deflection v(x)', m));
            xlabel(sprintf('x along member (%s)', l_unit));
            ylabel(sprintf('v (%s)', l_unit));  hold off;

            subplot(nC, 2, 2*k);  hold on;  grid on;
            plot(x, thetadiag{m}, '-', 'Color', colC, 'LineWidth', 1.5);
            plot([x(1) x(end)], [0 0], 'k-');
            plot(x(it), thetadiag{m}(it), 'ro', 'MarkerFaceColor', 'r');
            if x(it) > x(end)/2, hAl = 'right'; else, hAl = 'left'; end
            text(x(it), thetadiag{m}(it), sprintf('  |\\theta|max = %.3e rad @ x = %.3g  ', ...
                abs(thetadiag{m}(it)), x(it)), 'FontSize', 8, 'HorizontalAlignment', hAl);
            title(sprintf('m%d slope \\theta(x)', m));
            xlabel(sprintf('x along member (%s)', l_unit));
            ylabel('\theta (rad)');  
            hold off;
        end
    end
end


%% ========================================================================
%  LOCAL FUNCTIONS (MATLAB requires these at the end of a script)
%  ========================================================================

%% Calculating the Cross sectional Area, Moment of Inertia, Radius of Gyration

function [Area, I, rg, c] = sections(sec) 
% SECTIONS  return the area, weak-axis moment of inertia and radius of gyration of a cross-section
% sec.shape names the shape; sec.dimensions holds its sizes in the model's length unit, in the order listed next to each case
    switch sec.shape % checking the shape of the section
        case "rectangle" % for the case of a rectanglar cross section
            b = sec.dimensions(1);
            t = sec.dimensions(2);
            c = min(t,b) / 2;
            Area = b * t;
            I1 = (b * t^3) / 12; 
            I2 = (t * b^3) / 12;
            I = min(I1, I2); % takes the smaller of the two inertias as the weak one
            rg = sqrt(I / Area); % radius of gyration
        case "circle" % for the case of a circular cross section
            d = sec.dimensions(1);
            c = d / 2;
            Area = pi * d^2 * (1/4);
            I = pi * d^4 * (1/64);
            rg = sqrt(I / Area); % radius of gyration
        case "hollow rectangle" % for the case of a hollow rectanglar cross section
            OB = sec.dimensions(1);
            OT = sec.dimensions(2);
            IB = sec.dimensions(3);
            IT = sec.dimensions(4);  
            c = min(OT,OB) / 2;
            Area = (OB * OT) - (IB * IT);
            I1 = (OB * OT^3)/12 - (IB * IT^3)/12; 
            I2 = (OB^3 * OT)/12 - (IB^3 * IT)/12;
            I = min(I1, I2); % takes the smaller of the two inertias as the weak one
            rg = sqrt(I / Area); % radius of gyration
        case "hollow circle" % for the case of a hollow circular cross section
            OD = sec.dimensions(1);
            ID = sec.dimensions(2);
            c = OD / 2;
            Area = pi * (OD^2 - ID^2) * (1/4);
            I = pi * (OD^4 - ID^4) * (1/64);
            rg = sqrt(I / Area); % radius of gyration
        case "custom shape" % for the case of having pre-determined values for the Area and Inertia
            Area = sec.dimensions(1);
            I = sec.dimensions(2);
            c = sec.dimensions(3);
            rg = sqrt(I / Area); % radius of gyration  
        otherwise
            error('Unknown shape entered, check for typo: %s', sec.shape)
    end   
end 

%% Truss Solver: Method of Joints (Statically Determinate Trusses Only) 

function [member_forces, reactions, len, L] = solveJoints(model, J, M)
% SOLVEJOINTS  Member forces and reactions from joint equilibrium
% Builds A (2J equations: x and y force balance at every joint) 
% Solves A*T = -L, where T = [member forces; reactions]
% Only works when the truss is statically determinate (members + reactions = 2J)
    len = zeros(M,1);
    support = 0; % number of reaction forces at support joints
    for r = 1:size(model.supports,1) % count the number of reaction forces
        if model.supports(r,2) == 1 % if there is a horizontal reaction force at joint r
            support = support + 1; % add 1 to count
        end
        if model.supports(r,3) == 1 % if there is a vertical reaction force at joint r
            support = support + 1; % add 1 to count
        end
    end

    A = zeros(2*J, M + support); % force coefficeint matrix for respective member tension at every joint
    
    for m = 1:M
        j1 = model.members(m,1); % takes first joint for member m
        j2 = model.members(m,2); % takes second joint for member m
        x1 = model.joints(j1, 1); % takes x position for joint 1
        y1 = model.joints(j1, 2); % takes y position for joint 1
        x2 = model.joints(j2, 1); % takes x position for joint 2
        y2 = model.joints(j2, 2); % takes y position for joint 2
        dx = x2 - x1; % finds x position vector
        dy = y2 - y1; % finds y position vector
        d = sqrt(dx^2 + dy^2); % finds position vector = length of member m
        len(m) = d; % stores length in len [vector]
        A(j1,m) = dx / d; % finds the x unit vector for member m at joint 1 
        A(j1+J,m) = dy / d; % finds the y unit vector for member m at joint 1 
        A(j2,m) = -1*A(j1,m); % finds the x unit vector for member m at joint 2
        A(j2+J,m) = -1*A(j1+J,m); % finds the y unit vector for member m at joint 2 
    end
    
    C = 1; % count variable
    for r = 1:size(model.supports,1) % count number of support joints
        j = model.supports(r,1); % takes support joint 
        if model.supports(r,2) == 1 % if there is a horizontal reaction force at joint r
            A(j,M+C) = 1; % insert 1 for the Sx column in the row of the reaction joint
            C = C+1; % add 1 to the counter
        end
        if model.supports(r,3) == 1 % if there is a vertical reaction force at joint r
            A(J+j,M+C) = 1; % insert 1 for the Sy column in the row of the reaction joint
            C = C+1; % add 1 to the counter
        end
    end
    
    L = zeros(2*J,1); % creates load vector
    for r = 1:size(model.loads,1)
        j = model.loads(r,1); % takes load joint
        Wx = model.loads(r,2); % takes horizontal load 
        Wy = model.loads(r,3); % takes vertical load 
        L(j) = L(j) + Wx;
        L(j+J) = L(j+J)+ Wy;
    end
    
    T = A \ (-L); % unknown forces
    member_forces = T(1:M); 
    reactions = T(M+1:end);
end

%% Truss Stiffness Solver (Any Truss Works)

function [member_forces, reactions, len, L, jointDisplacement, memberEndForces, xdiag, Vdiag, Mdiag, member_shear, vdiag, thetadiag, udiag, hasPartialDist] = solveStiffness(model, J, M, member_Elastic, member_Area, member_Inertia, member_Type)
% SOLVESTIFFNESS  Member forces, reactions and joint displacements by the direct stiffness method
% Each member acts as an axial spring of stiffness E*A/L
% The member stiffness matrices are assembled into a global matrix K (2J x 2J), 
% K * u = L is solved for the joint displacements (u) at the free DOFs (supported DOFs have u = 0) 
% Reactions follow from K*u - L at the supported DOFs
% Each member force from its change in length: N = (E*A/L) * delta
% Works for statically determinate and indeterminate trusses; stops with an error if the structure is unstable (a mechanism or too few supports)
    len = zeros(M,1);
    memberEndForces = zeros(M,6);
    fixedDOF = []; 
    jointDisplacement = zeros(3*J,1);

    for r = 1:size(model.supports,1) % collects fixed DOFs
        if model.supports(r,2) == 1 % if there is a horizontal reaction force at joint r
           fixedDOF(end+1) = model.supports(r,1);
        end
        if model.supports(r,3) == 1 % if there is a vertical reaction force at joint r
           fixedDOF(end+1) = J + model.supports(r,1);
        end
        if model.supports(r,4) == 1 % if there is n reaction moment at joint r
           fixedDOF(end+1) = 2*J + model.supports(r,1);
        end        
    end
    freeDOF = setdiff(1:3*J, fixedDOF); % every DOF that is not held

    L = zeros(3*J,1); % creates load vector
    for r = 1:size(model.loads,1)
        j = model.loads(r,1); % takes load joint
        Wx = model.loads(r,2); % takes horizontal load 
        Wy = model.loads(r,3); % takes vertical load 
        Mz = model.loads(r,4); % takes external applied rotational moment
        L(j) = L(j) + Wx;
        L(j+J) = L(j+J)+ Wy;
        L(j+(2*J)) = L(j+(2*J)) + Mz;
    end

    hasDistLoads = isfield(model, 'distributedLoads') && ~isempty(model.distributedLoads);
    if hasDistLoads
        distLoads = model.distributedLoads;
    else
        distLoads = zeros(0, 6);
    end

    K = zeros(3*J, 3*J);
    c = zeros(M,1);
    s = zeros(M,1);
    klocalAll = cell(M,1);
    TAll = cell(M,1);
    Q_local = cell(M,1);
    xdiag = cell(M,1);
    Vdiag = cell(M,1);
    Mdiag = cell(M,1);

    vdiag = cell(M,1);
    thetadiag = cell(M,1);
    udiag = cell(M,1);
    hasPartialDist = false(M,1);

    for m = 1:M
        j1 = model.members(m,1); % takes first joint for member m
        j2 = model.members(m,2); % takes second joint for member m
        x1 = model.joints(j1, 1); % takes x position for joint 1
        y1 = model.joints(j1, 2); % takes y position for joint 1
        x2 = model.joints(j2, 1); % takes x position for joint 2
        y2 = model.joints(j2, 2); % takes y position for joint 2
        dx = x2 - x1; % finds x position vector
        dy = y2 - y1; % finds y position vector
        d = sqrt(dx^2 + dy^2); % finds position vector = length of member m
        len(m) = d; % stores length in len [vector]
        c(m) = dx/len(m); % direction cosines of the member
        s(m) = dy/len(m);

        switch member_Type(m)
            case 1 % for trusses
                ke = (member_Elastic(m) * member_Area(m) / len(m)) * [ c(m)^2      c(m)*s(m)  -c(m)^2     -c(m)*s(m);
                                                                       c(m)*s(m)   s(m)^2     -c(m)*s(m)  -s(m)^2;
                                                                      -c(m)^2     -c(m)*s(m)   c(m)^2      c(m)*s(m);
                                                                      -c(m)*s(m)  -s(m)^2      c(m)*s(m)   s(m)^2 ];
                DOFlist = [j1, J+j1, j2, J+j2]; % global DOFs of this member as [x1 , y1, x2, y2]
                K(DOFlist,DOFlist) = K(DOFlist,DOFlist) + ke; % add (not replace) since joints are shared   

            case 2 % for frames
                kEA = member_Elastic(m) * member_Area(m) / len(m);
                kEI = member_Elastic(m) * member_Inertia(m);
                l = len(m);
                klocal = [kEA       0             0           -kEA       0            0;
                          0         12*kEI/l^3    6*kEI/l^2    0        -12*kEI/l^3   6*kEI/l^2;
                          0         6*kEI/l^2     4*kEI/l      0        -6*kEI/l^2,   2*kEI/l;
                          -kEA      0             0            kEA       0            0;
                          0        -12*kEI/l^3   -6*kEI/l^2    0         12*kEI/l^3  -6*kEI/l^2;
                          0         6*kEI/l^2     2*kEI/l      0        -6*kEI/l^2    4*kEI/l];
                R = [c(m) s(m) 0;
                    -s(m) c(m) 0;
                    0     0    1];
                T = blkdiag(R, R);
                ke = T.' * klocal * T;
                DOFlist = [j1, J+j1, 2*J+j1, j2, J+j2, 2*J+j2]; % global DOFs of this member as  [x1, y1, theta 1, x1, y1, theata 2]
                K(DOFlist,DOFlist) = K(DOFlist,DOFlist) + ke;
                TAll{m} = T;
                klocalAll{m} = klocal;        

                % Equivalent nodal loads Q = [Fx1; Fy1; M1; Fx2; Fy2; M2]
                Q_loc = zeros(6,1);
                if ~isempty(distLoads)
                    rows_m = find(distLoads(:,1) == m);
                    for idx = rows_m(:).'
                        w1 = distLoads(idx, 2);
                        w2 = distLoads(idx, 3);
                        xa = distLoads(idx, 4);
                        xb = distLoads(idx, 5);
                        if size(distLoads,2) >= 6
                            dir_flag = distLoads(idx, 6);
                        else
                            dir_flag = 2; % default to global y
                        end

                        if xb <= xa
                            xa = 0;
                            xb = d;
                        else
                            xa = max(0, xa);
                            xb = min(d, xb);
                        end

                        if xb > xa && (w1 ~= 0 || w2 ~= 0)
                            if xb == xa
                                q_fun = @(x) w1 * ones(size(x));
                            else
                                q_fun = @(x) w1 + (w2 - w1) * ((x - xa) / (xb - xa));
                            end

                            if dir_flag == 1
                                q_perp_fun  = q_fun;
                                q_axial_fun = @(x) zeros(size(x));
                            elseif dir_flag == 2
                                q_perp_fun  = @(x) c(m) * q_fun(x);
                                q_axial_fun = @(x) s(m) * q_fun(x);
                            else
                                error('Unknown distributed load direction %g on member %d.', dir_flag, m);
                            end

                            N1 = @(x) 1 - 3*(x/d).^2 + 2*(x/d).^3;
                            N2 = @(x) d*((x/d) - 2*(x/d).^2 + (x/d).^3);
                            N3 = @(x) 3*(x/d).^2 - 2*(x/d).^3;
                            N4 = @(x) d*(-(x/d).^2 + (x/d).^3);

                            Na1 = @(x) 1 - (x/d);
                            Na2 = @(x) (x/d);

                            Q_loc(1) = Q_loc(1) + integral(@(x) q_axial_fun(x) .* Na1(x), xa, xb);
                            Q_loc(2) = Q_loc(2) + integral(@(x) q_perp_fun(x)  .* N1(x),  xa, xb);
                            Q_loc(3) = Q_loc(3) + integral(@(x) q_perp_fun(x)  .* N2(x),  xa, xb);
                            Q_loc(4) = Q_loc(4) + integral(@(x) q_axial_fun(x) .* Na2(x), xa, xb);
                            Q_loc(5) = Q_loc(5) + integral(@(x) q_perp_fun(x)  .* N3(x),  xa, xb);
                            Q_loc(6) = Q_loc(6) + integral(@(x) q_perp_fun(x)  .* N4(x),  xa, xb);
                        end
                    end
                end
                Q_local{m} = Q_loc;
                L(DOFlist) = L(DOFlist) + T.' * Q_loc;
        end
    end

    % Assemble the global stiffness matrix, one member at a time
    
    rotDOFs = (2*J + 1):(3*J);
    rotDiag = diag(K(rotDOFs, rotDOFs));
    autoFixedDOF = rotDOFs(abs(rotDiag) <= 1e-12);
    freeDOF = setdiff(1:3*J, [fixedDOF(:); autoFixedDOF(:)]);

    % Stop if the free part of K cannot be inverted (structure can move freely)
    if ~isempty(freeDOF)  
        Kff = rcond(K(freeDOF,freeDOF));
        if Kff < 1e-12
            error('Structure is unstable or under-supported (rcond = %e).', Kff);
        end
    end    
    

    % Solve K_ff * u_f = L_f for the free displacements (fixed ones stay 0)
    jointDisplacement(freeDOF) = K(freeDOF, freeDOF) \ L(freeDOF);

    % Leftover force at every DOF: reactions at fixed DOFs, ~0 at free DOFs
    reactions = K * jointDisplacement - L;
    if max(abs(reactions(freeDOF))) > 1e-6 * max(abs(L))
        warning('Equilibrium not satisfied at free DOFs - check the solve.')
    end
    reactions = reactions(fixedDOF); % keeps only the reactions at supported DOFs

    %  Member forces from the change in length: N = (EA/L)*[-c -s c s]*u_member
    member_shear = zeros(M,2); % V start, V end
    member_forces = zeros(M,1); 

    for m = 1:M
        j1 = model.members(m,1); % takes first joint for member m
        j2 = model.members(m,2); % takes second joint for member m
        d = len(m);
        switch member_Type(m)
            case 1
                if ~isempty(distLoads) && any(distLoads(:,1) == m)
                    warning('Distributed load on member %d ignored, truss members only take joint loads.', m);
                end
                DOFlist = [j1, J+j1, j2, J+j2]; % [x1, y1, x1, y1]
                member_forces(m) = (member_Elastic(m) * member_Area(m) / len(m)) * [-c(m) -s(m) c(m) s(m)] * jointDisplacement(DOFlist);
                xdiag{m} = [0, d]; 
                Vdiag{m} = [0, 0]; 
                Mdiag{m} = [0, 0];
                vdiag{m} = [0, 0];
                thetadiag{m} = [0, 0];
                udiag{m} = [0, 0];
            case 2
                DOFlist = [j1, J+j1, 2*J+j1, j2, J+j2, 2*J+j2]; % [x1, y1, theta 1, x1, y1, theata 2]
                f = klocalAll{m} * TAll{m} * jointDisplacement(DOFlist) - Q_local{m};
                memberEndForces(m, :) = f.';
                member_forces(m) = f(4);

                % Shear and moment profile along x in [0, d]
                pts = linspace(0, d, 2001);
                if ~isempty(distLoads)
                    rows_m = find(distLoads(:,1) == m);
                    for idx = rows_m(:).'
                        xa_i = distLoads(idx, 4);
                        xb_i = distLoads(idx, 5);
                        if xb_i > xa_i
                            pts = [pts, max(0, xa_i), min(d, xb_i)];
                        end
                    end
                end

                x_grid = unique(sort(pts));
                q_perp_grid = zeros(size(x_grid));
                if ~isempty(distLoads)
                    rows_m = find(distLoads(:,1) == m);
                    for idx = rows_m(:).'
                        w1 = distLoads(idx, 2);
                        w2 = distLoads(idx, 3);
                        xa = distLoads(idx, 4);
                        xb = distLoads(idx, 5);
                        if size(distLoads,2) >= 6
                            dir_flag = distLoads(idx, 6);
                        else
                            dir_flag = 2;
                        end
                        if xb <= xa
                            xa = 0; xb = d;
                        else
                            xa = max(0, xa); xb = min(d, xb);
                        end
                        in_span = (x_grid >= xa - 1e-12) & (x_grid <= xb + 1e-12);
                        if any(in_span)
                            if xb == xa
                                q_seg = w1 * ones(1, nnz(in_span));
                            else
                                q_seg = w1 + (w2 - w1) * ((x_grid(in_span) - xa) / (xb - xa));
                            end
                            if dir_flag == 1
                                q_perp_grid(in_span) = q_perp_grid(in_span) + q_seg;
                            elseif dir_flag == 2
                                q_perp_grid(in_span) = q_perp_grid(in_span) + c(m) * q_seg;
                            end
                        end
                    end
                end

                V_x = f(2) + cumtrapz(x_grid, q_perp_grid);
                M_x = -f(3) + f(2) * x_grid + cumtrapz(x_grid, cumtrapz(x_grid, q_perp_grid));
                member_shear(m, :) = [V_x(1), V_x(end)];
                u_loc = TAll{m} * jointDisplacement(DOFlist); % [u1; v1; theta1; u2; v2; theta2]
                u1 = u_loc(1);  v1 = u_loc(2);  th1 = u_loc(3);
                u2 = u_loc(4);  v2 = u_loc(5);  th2 = u_loc(6);

                kEI = member_Elastic(m) * member_Inertia(m);
                th_x = th1 + cumtrapz(x_grid, M_x / kEI);
                v_x  = v1  + cumtrapz(x_grid, th_x);
                u_x  = u1  + (u2 - u1) * (x_grid / d);

                % Check integrated end 2 against solved v2 and theta2
                v_tol = 1e-4 * max(abs(v_x)) + 1e-15 * max(1, d);
                th_tol = 1e-4 * max(abs(th_x)) + 1e-15;
                if abs(v_x(end) - v2) > v_tol || abs(th_x(end) - th2) > th_tol
                    warning('Member %d deflection integration end mismatch (dv=%.2e, dth=%.2e).', ...
                        m, v_x(end) - v2, th_x(end) - th2);
                end

                % Detect if any distributed load on member m covers only part of [0, d]
                if ~isempty(distLoads)
                    rows_m = find(distLoads(:,1) == m);
                    for idx = rows_m(:).'
                        xa_i = distLoads(idx, 4);
                        xb_i = distLoads(idx, 5);
                        if (xb_i > xa_i) && (xa_i > 1e-12 || xb_i < d - 1e-12)
                            hasPartialDist(m) = true;
                        end
                    end
                end

                xdiag{m} = x_grid;
                Vdiag{m} = V_x;
                Mdiag{m} = M_x;
                vdiag{m} = v_x;
                thetadiag{m} = th_x;
                udiag{m} = u_x;
        end
    end
end

%% Local formatting helper function to clean polynomial strings for v(x) and theta(x) 

function s = formatPolyStr(p, lhs, L)
% FORMATPOLYSTR Format polynomial p (descending powers of x) over [0, L],
% dropping terms whose contribution |a_k|*L^k is < 1e-6 of the largest term.
    deg = numel(p) - 1;
    contrib = zeros(size(p));
    for k = 1:numel(p)
        pwr = deg - k + 1;
        contrib(k) = abs(p(k)) * (L^pwr);
    end
    tol = 1e-6 * max(contrib);
    if tol == 0
        s = sprintf('%s = 0', lhs);
        return;
    end

    terms = strings(0);
    for k = 1:numel(p)
        c = p(k);
        pwr = deg - k + 1;
        if contrib(k) <= tol
            continue;
        end
        if isempty(terms)
            if c < 0
                signStr = "- ";
            else
                signStr = "";
            end
        else
            if c < 0
                signStr = " - ";
            else
                signStr = " + ";
            end
        end
        magStr = sprintf('%.3e', abs(c));
        if pwr == 0
            terms(end+1) = signStr + magStr; %#ok<AGROW>
        elseif pwr == 1
            terms(end+1) = signStr + magStr + "*x"; %#ok<AGROW>
        else
            terms(end+1) = signStr + magStr + sprintf("*x^%d", pwr); %#ok<AGROW>
        end
    end
    if isempty(terms)
        s = sprintf('%s = 0', lhs);
    else
        s = sprintf('%s = %s', lhs, strjoin(terms, ''));
    end
end

%% Setting the Truss/Beam model

function model = design()
% DESIGN  Describes the structure to analyze. Edit this to model a new truss
%   joints          [x y] of each joint (row number = joint number)
%   members         [joint1 joint2] of each member (row number = member number)
%   supports        [joint, holds x (1/0), holds y (1/0)]  pin = [j 1 1], roller = [j 0 1]
%   loads           [joint, Fx, Fy]   (one row per load; negative Fy = downward)
%   memberSections, memberMaterials, memberK   one entry per member
    X = [0, 9, 15, 21, 27, 4, 9, 15, 21];
    Y = [0, 0,  0,  0,  0, 5, 9,  9,  9];
    model.joints = [X.', Y.']; % [X Y pairing]
    model.members = [1 2; 2 3; 3 4; 4 5; 1 6; 2 6; 6 7; 2 7; 2 8; 3 8; 4 8; 4 9; 5 9; 7 8; 8 9]; % [joint connection pairing]
    model.supportList = [1 1; 5 2]; % [joint, support type]
    model.loads = [2 0 -32 0]; % [joint, horizontal load, vertical load, external applied moment]
    model.distributedLoads = zeros(0, 6); % [member, starting value of distributed load (force/length unit), ending value of distributed load (force/length unit), x position of beginning of distributed load (length unit), x position of end of distributed load (length unit), direction of distributed load]
    % when there are no distributed loads, model.distributedLoads = zeros(0, 6);
    model.units = ["oz", "in"]; % [force units, length units] -> [(lbs, oz, kip, N), (in, ft, m, km)]
    model.memberSections = [1; 1; 1 ; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1]; % shape of every member (1 = rectangle, 2 = circle, ...)
    model.memberMaterials = [1; 1; 1 ; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1]; % material of every member (1 = acrylic, 2 = steel, ...)
    model.memberK = [1; 1; 1 ; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1]; % K factor value of every member
    model.bucklingMode = "theoretical"; % "calibrated" (pre-determined constants for pcr), or "theoretical" (uses property/diemsion values for pcr)
    model.calibration = [3750, -2]; % [ coefficeint A, alpha] -> Pcr = A * L^alpha (alpha should be a negative number)
    model.calibrationUnits = ["oz", "in"];
    model.memberType = [1; 1; 1 ; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1]; % 1 = "truss", 2 = "frame" (truss for pinned ends, frame for rigid ends)
    model.solverMode = "joints"; % "joints" (method of joints) or "stiffness" (stiffness method)




    % different reactions
    model.reactions(1).name = "pin";
    model.reactions(1).DOFs = [1 1 0]; % [horizontal DOF, vertical DOF, no rotational DOF]
    model.reactions(2).name = "roller";
    model.reactions(2).DOFs = [0 1 0]; % [no horizontal DOF, vertical DOF, no rotational DOF]
    model.reactions(3).name = "wall roller";
    model.reactions(3).DOFs = [1 0 0]; % [horizontal DOF, no vertical DOF, no rotational DOF]
    model.reactions(4).name = "fixed";
    model.reactions(4).DOFs = [1 1 1]; % [horizontal DOF, vertical DOF, rotational DOF]

    % setting up the reactions and joint pairs
    model.supports = zeros(size(model.supportList,1), 4);
    model.supportNames = strings(size(model.supportList,1),1);
    for i = 1:size(model.supports,1)
        j = model.supportList(i,1);
        supType = model.supportList(i,2);  
        DOFs = model.reactions(supType).DOFs;
        name = model.reactions(supType).name;
        model.supports(i,:) = [j,DOFs(1),DOFs(2), DOFs(3)];
        model.supportNames(i) = name; 
    end

    % different shapes (dimensions in model length units)
    model.sections(1).shape = "rectangle";
    model.sections(1).dimensions = [1.2, 0.0815]; % [base, thickness]
    model.sections(2).shape = "circle";
    model.sections(2).dimensions = [2]; % [diameter]
    model.sections(3).shape = "hollow rectangle";
    model.sections(3).dimensions = [2, 2, 1, 1]; % [outer base, outer thickness, inner base, inner thickness]
    model.sections(4).shape = "hollow circle";
    model.sections(4).dimensions = [0.1, 0.08]; % [outer diamter, inner diameter]
    model.sections(5).shape = "custom shape";
    model.sections(5).dimensions = [2, 1.5, 0.5]; %[cross sectional area, moment of inertia along weak axis, distance from the neutral axis to the extreme outer fiber]
    
    % different materials [elastic modulus, tensile strength, compressive strength] in psi
    model.materials(1).name = "acrylic"; % PMMA / Plexiglas
    model.materials(1).properties = [435000, 9500, 18000];
    model.materials(2).name = "steel"; % Structural steel (ASTM A36)
    model.materials(2).properties = [29000000, 36000, 36000];
    model.materials(3).name = "aluminum"; % 6061-T6 aluminum alloy
    model.materials(3).properties = [10000000, 39500, 39500];
    model.materials(4).name = "wood"; % Douglas fir (parallel to grain)
    model.materials(4).properties = [1950000, 17600, 7230];
    model.materials(5).name = "brass"; % C36000 free-cutting brass
    model.materials(5).properties = [15000000, 43500, 52900];
    model.materials(6).name = "cast iron"; % Gray cast iron (ASTM Class 30)
    model.materials(6).properties = [15000000, 30000, 109000];
    model.materials(7).name = "copper"; % C11000 pure copper (annealed)
    model.materials(7).properties = [17000000, 10000, 10000];
    model.materials(8).name = "titanium"; % Ti-6Al-4V (Grade 5)
    model.materials(8).properties = [16500000, 142000, 146000];
    model.materials(9).name = "concrete"; % Standard structural concrete
    model.materials(9).properties = [3100000, 500, 3500];
    model.materials(10).name = "balsa wood"; % Model truss balsa (parallel to grain)
    model.materials(10).properties = [475000, 2445, 1425];

end
