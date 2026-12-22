// AUTO-GENERATED from vuesp.config.yaml — do not edit by hand.
// Run: node scripts/generators/config.mjs

import { CardButton, CardPalette } from 'vuesp-components/components';
import CardChart from '@/components/dashboard/CardChart.vue';

export const DASHBOARD_CARDS = {
  button: CardButton,
  palette: CardPalette,
  chart: CardChart,
} as const;

export const DASHBOARD_CARD_TYPES = ["button","palette","chart"] as const;
