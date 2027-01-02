function [W, feat_a, feat_b] = csp_fit_transform(epochs_a, epochs_b, n_pairs, reg)
%CSP_FIT_TRANSFORM Regularized two-class Common Spatial Pattern (CSP) for Motor Imagery.
%   Input epochs_a, epochs_b: [n_epochs x n_samples x n_channels] (ADS1299-Core-SDK convention).
%   Returns spatial filter matrix W [2*n_pairs x n_channels] and normalized log-variance
%   features feat_a, feat_b. Trace-scaled diagonal regularization prevents rank-deficiency
%   crashes after Common Average Reference (CAR).

    if nargin < 3 || isempty(n_pairs)
        n_pairs = 2;
    end
    if nargin < 4 || isempty(reg)
        reg = 1e-3;
    end

    [~, ~, n_ch] = size(epochs_a);
    n_pairs = min(n_pairs, max(1, floor(n_ch / 2)));

    Ca = mean_trace_cov(epochs_a);
    Cb = mean_trace_cov(epochs_b);
    Csum = Ca + Cb;
    scale = trace(Csum) / max(n_ch, 1);
    Creg = (1 - reg) * Csum + reg * scale * eye(n_ch);

    [V, D] = eig(Ca, Creg);
    [~, order] = sort(real(diag(D)), 'descend');
    V = real(V(:, order));
    idx = unique([1:n_pairs, (n_ch - n_pairs + 1):n_ch], 'stable');
    W = V(:, idx).';

    feat_a = project_logvar(epochs_a, W);
    feat_b = project_logvar(epochs_b, W);
end

function C = mean_trace_cov(ep)
    [n_ep, ~, n_ch] = size(ep);
    C = zeros(n_ch, n_ch);
    for k = 1:n_ep
        X = squeeze(ep(k, :, :));
        X = X - mean(X, 1);
        Ck = (X.' * X);
        tr = trace(Ck);
        if tr > 0
            C = C + Ck / tr;
        end
    end
    C = C / max(n_ep, 1);
end

function F = project_logvar(ep, W)
    n_ep = size(ep, 1);
    n_f = size(W, 1);
    F = zeros(n_ep, n_f);
    for k = 1:n_ep
        X = squeeze(ep(k, :, :));
        X = X - mean(X, 1);
        Z = X * W.';
        v = var(Z, 1, 1);
        v = v / max(sum(v), 1e-15);
        F(k, :) = log(max(v, 1e-15));
    end
end
